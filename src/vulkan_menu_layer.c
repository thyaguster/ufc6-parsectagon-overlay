/* Draw the menu into the presented swapchain image. No desktop popup is involved.
   One source for every game: build with OVERLAY_GAME=6 (default), 4 or 3. */
#ifndef OVERLAY_GAME
#define OVERLAY_GAME 6
#endif
#define WIN32_LEAN_AND_MEAN
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vk_layer.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "screenshot_png.h"
#include "screenshot_overlay.h"
#include "photo_effects.h"
#include <objbase.h>
#include "overlay_layout.h"
#if OVERLAY_GAME!=6
#define DEBUG_LOG_SETTINGS L"ufc4-quit-menu.ini"
#define DEBUG_LOG_FILE L"ufc4-overlay-debug.log"
#endif
#include "debug_log.h"

#define MENU_W 570
#define MENU_H 372
#define MENU_BYTES (MENU_W * MENU_H * 4)
#define MAX_IMAGES 16
#define MAX_SWAPS 4
#define MAX_DEVICES 4
#if OVERLAY_GAME==6
#define LAYER_LOG L"ufc6-quit-menu-vulkan.log"
#define CORE_EXPORT(name) "Ufc6" name
#elif OVERLAY_GAME==4
#define LAYER_LOG L"ufc4-actions-vulkan.log"
#define LAYER_CORE L"ufc4_actions_core.dll"
#define CORE_EXPORT(name) "Ufc4" name
#elif OVERLAY_GAME==3
#define LAYER_LOG L"ufc3-actions-vulkan.log"
#define LAYER_CORE L"ufc3_actions_core.dll"
#define CORE_EXPORT(name) "Ufc4" name /* UFC 3 shares the UFC 4 core interface. */
#else
#error Unknown OVERLAY_GAME
#endif
typedef BOOL (*RenderFn)(void *,uint32_t);
typedef void (*ExtentFn)(uint32_t,uint32_t,uint32_t *,uint32_t *);
typedef void (*ActiveFn)(void);
typedef BOOL (*ScreenshotRequestFn)(void);
typedef void (*ScreenshotResultFn)(BOOL);
typedef void (*ScreenshotResultPathFn)(BOOL,const wchar_t*);
typedef void (*ScreenshotCapabilityFn)(BOOL);
static HINSTANCE self;
static SRWLOCK guard=SRWLOCK_INIT;
static RenderFn render_menu;
static ExtentFn menu_extent,overlay_position;
static ActiveFn mark_active;
static ScreenshotRequestFn overlay_blend;
typedef BOOL (*OverlayScrimFn)(int*,float*);
static OverlayScrimFn overlay_scrim;
typedef uint64_t (*FrameIdFn)(void);
static FrameIdFn menu_frame_id;
typedef BOOL (*PhotoEffectsFn)(PhotoEffects*);
typedef uint32_t (*PhotoMarkFn)(void*,uint32_t);
static PhotoEffectsFn photo_effects;static PhotoMarkFn photo_mark;
static ScreenshotRequestFn screenshot_request;
typedef void (*OnlineTabFrameFn)(const void*,BOOL);
static ScreenshotRequestFn online_tab_probe_request;
static OnlineTabFrameFn online_tab_frame;
typedef void (*StartupFrameFn)(const void*,uint32_t,uint32_t);
static ScreenshotRequestFn startup_probe_request;
static StartupFrameFn startup_probe_frame;
static ScreenshotResultFn screenshot_result;
static ScreenshotResultPathFn screenshot_result_path;
static ScreenshotCapabilityFn screenshot_capability;
#ifdef PHOTO_BLEND_GPU_TEST
static int blend_test_passed,blend_test_failed,upload_test_skipped;
__declspec(dllexport) int Ufc6LayerTestSkippedUploads(void){return upload_test_skipped;}
__declspec(dllexport) int Ufc6LayerTestBlend(void){return blend_test_passed|(blend_test_failed<<16);}
#endif
static VkInstance instance;
static PFN_vkGetInstanceProcAddr next_gipa;
static PFN_GetPhysicalDeviceProcAddr next_phys;

#define DEVICE_PROCS(X) \
 X(DestroyDevice) X(GetDeviceQueue) X(GetDeviceQueue2) X(CreateSwapchainKHR) \
 X(DestroySwapchainKHR) X(GetSwapchainImagesKHR) X(QueuePresentKHR) X(QueueSubmit) \
 X(DeviceWaitIdle) X(CreateCommandPool) X(DestroyCommandPool) X(AllocateCommandBuffers) \
 X(ResetCommandBuffer) X(BeginCommandBuffer) X(EndCommandBuffer) X(CmdPipelineBarrier) \
 X(CmdCopyBufferToImage) X(CmdCopyImageToBuffer) X(CmdClearColorImage) X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) \
 X(AllocateMemory) X(FreeMemory) X(BindBufferMemory) X(MapMemory) X(UnmapMemory) \
 X(FlushMappedMemoryRanges) X(InvalidateMappedMemoryRanges) X(CreateFence) X(DestroyFence) X(WaitForFences) X(GetFenceStatus) X(ResetFences) \
 X(CreateSemaphore) X(DestroySemaphore) \
 X(CreateImageView) X(DestroyImageView) X(CreateRenderPass) X(DestroyRenderPass) \
 X(CreateFramebuffer) X(DestroyFramebuffer) X(CreateShaderModule) X(DestroyShaderModule) \
 X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateGraphicsPipelines) X(DestroyPipeline) \
 X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreateDescriptorPool) X(DestroyDescriptorPool) \
 X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CmdBeginRenderPass) X(CmdEndRenderPass) \
 X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdPushConstants) X(CmdBindVertexBuffers) X(CmdDraw) X(CmdSetViewport) X(CmdSetScissor)
typedef struct {VkBuffer buffer;VkDeviceMemory memory;void *mapped;int coherent;} EffectBuffer;
typedef struct {VkBuffer buffer;VkDeviceMemory memory;void *mapped;int coherent;} Capture;
/* A probe copied in the commands of one frame. It is read on a later present, once that frame's fence has
   signaled, so the game never waits for the GPU because of it. Its buffer is kept for the swapchain's life. */
typedef struct {Capture buffer;uint32_t frame;int pending;} Probe;
typedef struct {
    VkCommandBuffer command;
    VkFence fence;
    VkSemaphore semaphore;
    VkBuffer buffer;
    VkDeviceMemory memory;
    void *mapped;
    void *pixels; /* Cached CPU raster/conversion storage; mapped upload may be uncached. */
    int coherent;
    VkDeviceSize buffer_bytes;
    VkDescriptorSet blend_set,fx_set;
    EffectBuffer fx_image,fx_mark;
    /* What the mapped buffer already holds, so an unchanged menu is not converted and copied again. */
    struct {uint64_t id;uint32_t width,height,x,y;int blend;} uploaded;
} Frame;
typedef struct {
    VkSwapchainKHR swap;
    VkExtent2D extent;
    VkFormat format;
    uint32_t count;
    VkImage images[MAX_IMAGES];
    Frame frames[MAX_IMAGES];
    VkCommandPool pool;
    uint32_t family;
    int supported, ready, failed, logged,capture_supported,blend_supported,blend_ready,blend_failed;
    VkImageView blend_views[MAX_IMAGES];
    VkFramebuffer blend_frames[MAX_IMAGES];
    VkRenderPass blend_pass;
    VkDescriptorSetLayout blend_descriptors;
    VkDescriptorPool blend_pool;
    VkPipelineLayout blend_layout;
    VkPipeline blend_pipeline;
    VkPipeline scrim_pipeline;
    int fx_ready,fx_failed,fx_trace_stage,fx_trace_filter;
    VkImageView fx_views[MAX_IMAGES];VkFramebuffer fx_frames[MAX_IMAGES];
    VkRenderPass fx_pass;VkDescriptorSetLayout fx_descriptors;VkDescriptorPool fx_pool;VkPipelineLayout fx_layout;VkPipeline fx_pipeline;
    Probe startup_probe,tab_probe;
} Swap;
typedef struct {
    VkDevice device;
    VkPhysicalDevice physical;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR surface_caps;
    void *key;
    PFN_vkGetDeviceProcAddr gdpa;
    PFN_vkSetDeviceLoaderData set_data;
    VkPhysicalDeviceMemoryProperties memory;
    struct {VkQueue queue;uint32_t family;} queues[16];
    uint32_t queue_count;
    VkQueueFlags family_flags[64];
    Swap swaps[MAX_SWAPS];
#define FIELD(n) PFN_vk##n n;
    DEVICE_PROCS(FIELD)
#undef FIELD
} Device;
static Device devices[MAX_DEVICES];

static void log_line(const char *line) {
    wchar_t path[MAX_PATH];GetModuleFileNameW(self,path,MAX_PATH);
    wchar_t *s=wcsrchr(path,L'\\');if(!s)return;lstrcpyW(s+1,LAYER_LOG);
    log_file_append(path,line);debug_log_write("vulkan",line);
}
/* The layer can be registered for every Vulkan program on the PC. Only describe programs that are
 * installed in the overlay's own folder. */
static int program_is_beside_layer(void){
    wchar_t program[MAX_PATH],layer[MAX_PATH];
    DWORD a=GetModuleFileNameW(NULL,program,MAX_PATH),b=GetModuleFileNameW(self,layer,MAX_PATH);
    if(!a||!b||a>=MAX_PATH||b>=MAX_PATH)return 0;
    wchar_t *p=wcsrchr(program,L'\\'),*l=wcsrchr(layer,L'\\');if(!p||!l)return 0;
    *p=*l=0;return !lstrcmpiW(program,layer);
}
static BOOL CALLBACK start_debug_log(PINIT_ONCE once,PVOID parameter,PVOID *context){
    (void)once;(void)parameter;(void)context;
    if(program_is_beside_layer())debug_log_start(self);
    return TRUE;
}
/* Presents call bind_menu every frame, so each reason is written once. */
static void bind_failed(const char *reason,DWORD error){
    static const char *volatile previous;
    if(InterlockedExchangePointer((void *volatile *)&previous,(void *)reason)==(void *)reason)return;
    debug_logf("vulkan","Overlay not connected: %s (error %lu)",reason,(unsigned long)error);
}
static Device *device_for(void *handle) {
    if(!handle)return NULL;
    void *key=*(void **)handle;
    for(int i=0;i<MAX_DEVICES;++i)if(devices[i].device&&devices[i].key==key)return &devices[i];
    return NULL;
}
#if OVERLAY_GAME==6
static BOOL CALLBACK find_generic_game_window(HWND window,LPARAM result) {
    DWORD pid=0;wchar_t cls[80];
    GetWindowThreadProcessId(window,&pid);
    if(pid!=GetCurrentProcessId()||!IsWindowVisible(window)||GetWindow(window,GW_OWNER))return TRUE;
    if(GetClassNameW(window,cls,80)&&!lstrcmpW(cls,L"SDL_app")){
        *(BOOL*)result=TRUE;return FALSE;
    }
    return TRUE;
}
#endif
static void bind_menu(void) {
    if(render_menu)return;
#if OVERLAY_GAME==6
    wchar_t executable[MAX_PATH];if(!GetModuleFileNameW(NULL,executable,MAX_PATH))return;
    wchar_t *exe_slash=wcsrchr(executable,L'\\');if(!exe_slash)return;
    const wchar_t *exe_name=exe_slash+1;
    int generic=!lstrcmpiW(exe_name,L"southpaw.exe")||!lstrcmpiW(exe_name,L"kyty_emulator.exe");
    if(lstrcmpiW(exe_name,L"UFC 6.exe")&&lstrcmpiW(exe_name,L"UFC 6 Parsec.exe")&&lstrcmpiW(exe_name,L"UFC 6 novo.exe")&&!generic){
        static volatile LONG reported;
        if(!InterlockedExchange(&reported,1)&&program_is_beside_layer()){
            char line[200];snprintf(line,sizeof(line),"Overlay not shown: %.80ls is not a game program it knows.",exe_name);log_line(line);
        }
        return;
    }
    /* Southpaw's launcher and engine share an executable. A launcher Vulkan
     * probe must not bind the game overlay; wait for its visible SDL window. */
    if(generic){BOOL game_window=FALSE;EnumWindows(find_generic_game_window,(LPARAM)&game_window);if(!game_window){bind_failed("no visible SDL game window yet",0);return;}}
    /* A launcher can probe Vulkan with inherited layer settings. Never load
     * controller hooks into that launcher or any other process. */
    wchar_t path[MAX_PATH];
    lstrcpynW(path,executable,MAX_PATH);
    wchar_t *s=wcsrchr(path,L'\\');if(!s)return;
    lstrcpyW(s+1,L"version.dll");
#else
    wchar_t path[MAX_PATH];GetModuleFileNameW(self,path,MAX_PATH);
    wchar_t *s=wcsrchr(path,L'\\');if(!s)return;
    lstrcpyW(s+1,L"sacredfire-game.exe");
    wchar_t executable[MAX_PATH];if(!GetModuleFileNameW(NULL,executable,MAX_PATH))return;
    if(lstrcmpiW(path,executable))return;
    /* A launcher can probe Vulkan with inherited layer settings. Never load
     * controller hooks into that launcher or any other process. */
    lstrcpyW(s+1,LAYER_CORE);
#endif
    HMODULE core=GetModuleHandleW(path);
    if(!core)core=LoadLibraryExW(path,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!core){bind_failed("the overlay core could not be loaded",GetLastError());return;}
    render_menu=(RenderFn)GetProcAddress(core,CORE_EXPORT("RenderMenu"));
    menu_extent=(ExtentFn)GetProcAddress(core,CORE_EXPORT("MenuExtent"));
    overlay_position=(ExtentFn)GetProcAddress(core,CORE_EXPORT("OverlayPosition"));
    overlay_blend=(ScreenshotRequestFn)GetProcAddress(core,"Ufc6OverlayBlend");
    menu_frame_id=(FrameIdFn)GetProcAddress(core,"Ufc6MenuFrameId");
#if OVERLAY_GAME==6 /* The older games never had the full-screen backdrop. */
    overlay_scrim=(OverlayScrimFn)GetProcAddress(core,"Ufc6OverlayScrim");
#endif
    photo_effects=(PhotoEffectsFn)GetProcAddress(core,"Ufc6PhotoEffects");photo_mark=(PhotoMarkFn)GetProcAddress(core,"Ufc6PhotoWatermark");
    mark_active=(ActiveFn)GetProcAddress(core,"Ufc6VulkanActive");
    screenshot_request=(ScreenshotRequestFn)GetProcAddress(core,CORE_EXPORT("ScreenshotRequest"));
    online_tab_probe_request=(ScreenshotRequestFn)GetProcAddress(core,"Ufc6OnlineTabProbeRequest");
    online_tab_frame=(OnlineTabFrameFn)GetProcAddress(core,"Ufc6OnlineTabFrame");
    startup_probe_request=(ScreenshotRequestFn)GetProcAddress(core,"Ufc6StartupProbeRequest");
    startup_probe_frame=(StartupFrameFn)GetProcAddress(core,"Ufc6StartupProbeFrame");
    screenshot_result=(ScreenshotResultFn)GetProcAddress(core,CORE_EXPORT("ScreenshotResult"));
    screenshot_result_path=(ScreenshotResultPathFn)GetProcAddress(core,CORE_EXPORT("ScreenshotResultPath"));
    screenshot_capability=(ScreenshotCapabilityFn)GetProcAddress(core,CORE_EXPORT("ScreenshotCapability"));
}
static void free_capture(Device *d,Capture *capture) {
    if(capture->mapped)d->UnmapMemory(d->device,capture->memory);
    if(capture->buffer)d->DestroyBuffer(d->device,capture->buffer,NULL);
    if(capture->memory)d->FreeMemory(d->device,capture->memory,NULL);
    memset(capture,0,sizeof(*capture));
}
static int allocate_capture_bytes(Device *d,uint64_t size,Capture *capture) {
    if(!size||size>UINT32_MAX)return 0;
    VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=size,
        .usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    if(d->CreateBuffer(d->device,&bi,NULL,&capture->buffer)!=VK_SUCCESS)return 0;
    VkMemoryRequirements req;d->GetBufferMemoryRequirements(d->device,capture->buffer,&req);
    uint32_t type=UINT32_MAX;
    for(uint32_t i=0;i<d->memory.memoryTypeCount;++i)
        if((req.memoryTypeBits&(1u<<i))&&(d->memory.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)){
            type=i;if((d->memory.memoryTypes[i].propertyFlags&(VK_MEMORY_PROPERTY_HOST_CACHED_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))==
                (VK_MEMORY_PROPERTY_HOST_CACHED_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))break;
        }
    if(type==UINT32_MAX)return 0;
    capture->coherent=(d->memory.memoryTypes[type].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)!=0;
    VkMemoryAllocateInfo mi={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=type};
    return d->AllocateMemory(d->device,&mi,NULL,&capture->memory)==VK_SUCCESS&&
        d->BindBufferMemory(d->device,capture->buffer,capture->memory,0)==VK_SUCCESS&&
        d->MapMemory(d->device,capture->memory,0,VK_WHOLE_SIZE,0,&capture->mapped)==VK_SUCCESS;
}
static int allocate_capture(Device *d,Swap *s,Capture *capture) {
    return allocate_capture_bytes(d,(uint64_t)s->extent.width*s->extent.height*4,capture);
}
#include "photo_blend.h"
#include "photo_effects_gpu.h"

/* The Pro engine can present A2B10G10R10 images. Vulkan copies use the
   swapchain's packed layout, while the menu and capture callbacks use BGRA8. */
static void pack_a2b10g10r10(void *pixels,size_t count){
    unsigned char *bytes=pixels;
    for(size_t i=0;i<count;++i){
        const unsigned char *p=bytes+i*4;
        uint32_t value=((uint32_t)(p[3]*3u+127u)/255u<<30)|
            ((uint32_t)(p[0]*1023u+127u)/255u<<20)|
            ((uint32_t)(p[1]*1023u+127u)/255u<<10)|
            (uint32_t)(p[2]*1023u+127u)/255u;
        memcpy(bytes+i*4,&value,4);
    }
}
static void unpack_a2b10g10r10(void *pixels,size_t count){
    unsigned char *bytes=pixels;
    for(size_t i=0;i<count;++i){
        uint32_t value;memcpy(&value,bytes+i*4,4);
        bytes[i*4]=(unsigned char)((((value>>20)&1023u)*255u+511u)/1023u);
        bytes[i*4+1]=(unsigned char)((((value>>10)&1023u)*255u+511u)/1023u);
        bytes[i*4+2]=(unsigned char)(((value&1023u)*255u+511u)/1023u);
        bytes[i*4+3]=(unsigned char)(((value>>30)&3u)*85u);
    }
}
/* The startup recognizer (startup_prompts.c) reads 2x2 pixels at points of a 960x540 grid: nine single
   points and the text block from (160,325) to (799,414). Only those pixels are copied, each to its own place
   in a frame-sized buffer, so the recognizer still reads the buffer as a whole frame. At 1080p that is about
   0.9 MB instead of 8 MB. Keep the points in step with startup_prompts.c. */
#define STARTUP_PROBE_REGIONS 10
static uint32_t startup_probe_map(uint32_t n,uint32_t size,uint32_t grid){return (uint32_t)(((uint64_t)n*size+size/2)/grid);}
static uint32_t startup_probe_regions(VkExtent2D e,VkBufferImageCopy *out){
    static const uint16_t spots[9][2]={{280,240},{420,270},{630,285},{240,135},{480,135},{720,135},{380,445},{580,445},{480,520}};
    uint32_t n=0;
    for(int i=0;i<STARTUP_PROBE_REGIONS;++i){
        uint32_t x0,y0,x1,y1;
        if(i<9){x0=startup_probe_map(spots[i][0],e.width,960);y0=startup_probe_map(spots[i][1],e.height,540);x1=x0+2;y1=y0+2;}
        else{x0=startup_probe_map(160,e.width,960);y0=startup_probe_map(325,e.height,540);
             x1=startup_probe_map(799,e.width,960)+2;y1=startup_probe_map(414,e.height,540)+2;}
        if(x1>e.width)x1=e.width;
        if(y1>e.height)y1=e.height;
        if(x0>=x1||y0>=y1)continue;
        out[n++]=(VkBufferImageCopy){.bufferOffset=((VkDeviceSize)y0*e.width+x0)*4,.bufferRowLength=e.width,.bufferImageHeight=e.height,
            .imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageOffset={(int32_t)x0,(int32_t)y0,0},.imageExtent={x1-x0,y1-y0,1}};
    }
    return n;
}
static void host_read_barrier(Device *d,Frame *f,VkBuffer buffer){
    VkBufferMemoryBarrier host={.sType=VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask=VK_ACCESS_HOST_READ_BIT,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.buffer=buffer,.size=VK_WHOLE_SIZE};
    d->CmdPipelineBarrier(f->command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&host,0,NULL);
}
static int probe_ready(Device *d,Probe *p,uint64_t bytes){
    if(p->buffer.buffer)return 1;
    if(allocate_capture_bytes(d,bytes,&p->buffer))return 1;
    free_capture(d,&p->buffer);return 0;
}
static void probe_invalidate(Device *d,Probe *p){
    if(p->buffer.coherent)return;
    VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=p->buffer.memory,.size=VK_WHOLE_SIZE};
    d->InvalidateMappedMemoryRanges(d->device,1,&range);
}
static int probe_finished(Device *d,Swap *s,Probe *p,int signaled){
    if(!p->pending||p->frame>=s->count)return 0;
    if(p->frame!=(uint32_t)signaled&&d->GetFenceStatus(d->device,s->frames[p->frame].fence)!=VK_SUCCESS)return 0;
    p->pending=0;probe_invalidate(d,p);return 1;
}
/* Hands finished probes to the core. "signaled" is a frame whose fence the caller has just waited for, or -1. */
static void probe_collect(Device *d,Swap *s,int signaled){
    int rgba=s->format==VK_FORMAT_R8G8B8A8_UNORM||s->format==VK_FORMAT_R8G8B8A8_SRGB;
    if(probe_finished(d,s,&s->startup_probe,signaled)){
        unsigned char *pixels=s->startup_probe.buffer.mapped;
        if(s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32){
            VkBufferImageCopy r[STARTUP_PROBE_REGIONS];uint32_t n=startup_probe_regions(s->extent,r);
            for(uint32_t i=0;i<n;++i)for(uint32_t y=0;y<r[i].imageExtent.height;++y)
                unpack_a2b10g10r10(pixels+r[i].bufferOffset+(VkDeviceSize)y*s->extent.width*4,r[i].imageExtent.width);
        }
        if(startup_probe_frame)startup_probe_frame(pixels,s->extent.width,s->extent.height);
    }
    if(probe_finished(d,s,&s->tab_probe,signaled)){
        if(s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32)unpack_a2b10g10r10(s->tab_probe.buffer.mapped,7);
        if(online_tab_frame)online_tab_frame(s->tab_probe.buffer.mapped,rgba);
    }
}
static void cleanup_swap(Device *d,Swap *s) {
    free_capture(d,&s->startup_probe.buffer);free_capture(d,&s->tab_probe.buffer);s->startup_probe.pending=s->tab_probe.pending=0;
    cleanup_effects(d,s);
    cleanup_blend(d,s);
    for(uint32_t i=0;i<s->count;++i){
        Frame *f=&s->frames[i];
        if(f->pixels)HeapFree(GetProcessHeap(),0,f->pixels);
        if(f->mapped)d->UnmapMemory(d->device,f->memory);
        if(f->buffer)d->DestroyBuffer(d->device,f->buffer,NULL);
        if(f->memory)d->FreeMemory(d->device,f->memory,NULL);
        if(f->fence)d->DestroyFence(d->device,f->fence,NULL);
        if(f->semaphore)d->DestroySemaphore(d->device,f->semaphore,NULL);
    }
    if(s->pool)d->DestroyCommandPool(d->device,s->pool,NULL);
    memset(s->frames,0,sizeof(s->frames));s->pool=VK_NULL_HANDLE;s->ready=0;
}
static int ensure_upload(Device *d,Frame *f,VkDeviceSize size) {
    if(size<=f->buffer_bytes)return 1;
    VkBuffer buffer=VK_NULL_HANDLE;VkDeviceMemory memory=VK_NULL_HANDLE;void *mapped=NULL;
    void *pixels=HeapAlloc(GetProcessHeap(),0,(SIZE_T)size);if(!pixels)return 0;
    VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=size,
        .usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    if(d->CreateBuffer(d->device,&bi,NULL,&buffer)!=VK_SUCCESS)goto fail;
    VkMemoryRequirements req;d->GetBufferMemoryRequirements(d->device,buffer,&req);
    uint32_t type=UINT32_MAX;
    for(uint32_t t=0;t<d->memory.memoryTypeCount;++t)
        if((req.memoryTypeBits&(1u<<t))&&(d->memory.memoryTypes[t].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)){
            type=t;if(d->memory.memoryTypes[t].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)break;
        }
    if(type==UINT32_MAX)goto fail;
    VkMemoryAllocateInfo mi={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=type};
    if(d->AllocateMemory(d->device,&mi,NULL,&memory)!=VK_SUCCESS||
        d->BindBufferMemory(d->device,buffer,memory,0)!=VK_SUCCESS||
        d->MapMemory(d->device,memory,0,VK_WHOLE_SIZE,0,&mapped)!=VK_SUCCESS)goto fail;
    if(f->pixels)HeapFree(GetProcessHeap(),0,f->pixels);
    if(f->mapped)d->UnmapMemory(d->device,f->memory);
    if(f->buffer)d->DestroyBuffer(d->device,f->buffer,NULL);
    if(f->memory)d->FreeMemory(d->device,f->memory,NULL);
    f->buffer=buffer;f->memory=memory;f->mapped=mapped;f->pixels=pixels;f->buffer_bytes=size;f->uploaded.id=0;
    f->coherent=(d->memory.memoryTypes[type].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)!=0;
    return 1;
fail:
    HeapFree(GetProcessHeap(),0,pixels);
    if(mapped)d->UnmapMemory(d->device,memory);
    if(buffer)d->DestroyBuffer(d->device,buffer,NULL);
    if(memory)d->FreeMemory(d->device,memory,NULL);
    return 0;
}
static int initialize_swap(Device *d,Swap *s,uint32_t family) {
    s->family=family;
    VkCommandPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,.queueFamilyIndex=family};
    if(d->CreateCommandPool(d->device,&pi,NULL,&s->pool)!=VK_SUCCESS)goto fail;
    VkCommandBuffer commands[MAX_IMAGES];
    VkCommandBufferAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool=s->pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=s->count};
    if(d->AllocateCommandBuffers(d->device,&ai,commands)!=VK_SUCCESS)goto fail;
    for(uint32_t i=0;i<s->count;++i){
        Frame *f=&s->frames[i];f->command=commands[i];
        if(d->set_data&&d->set_data(d->device,f->command)!=VK_SUCCESS)goto fail;
        VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,.flags=VK_FENCE_CREATE_SIGNALED_BIT};
        VkSemaphoreCreateInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        if(d->CreateFence(d->device,&fi,NULL,&f->fence)!=VK_SUCCESS||
            d->CreateSemaphore(d->device,&si,NULL,&f->semaphore)!=VK_SUCCESS)goto fail;
    }
    s->ready=1;log_line("Swapchain menu resources ready.");return 1;
fail:
    cleanup_swap(d,s);s->failed=1;log_line("Unable to initialize swapchain menu resources.");return 0;
}
static VkResult VKAPI_CALL menu_present(VkQueue queue,const VkPresentInfoKHR *info) {
    Device *d=device_for(queue);if(!d)return VK_ERROR_INITIALIZATION_FAILED;
    bind_menu();
    if(!render_menu||info->swapchainCount!=1)return d->QueuePresentKHR(queue,info);
    AcquireSRWLockExclusive(&guard);
    Swap *s=NULL;for(int i=0;i<MAX_SWAPS;++i)if(d->swaps[i].swap==info->pSwapchains[0])s=&d->swaps[i];
    uint32_t index=info->pImageIndices[0],family=UINT32_MAX;
    for(uint32_t i=0;i<d->queue_count;++i)if(d->queues[i].queue==queue)family=d->queues[i].family;
    if(s&&s->ready)probe_collect(d,s,-1);
    int capture_mode=screenshot_request?screenshot_request():0;
    int capture=capture_mode!=0,include_overlay=capture_mode==2;
    int probe=s&&s->capture_supported&&!s->startup_probe.pending&&startup_probe_request&&startup_probe_frame&&startup_probe_request();
    int readback=capture;
    static ULONGLONG next_online_probe;
    ULONGLONG now=GetTickCount64();
    int tab_probe=s&&s->capture_supported&&!s->tab_probe.pending&&s->extent.width>=800&&s->extent.height>=450&&
        now>=next_online_probe&&online_tab_probe_request&&online_tab_frame&&online_tab_probe_request();
    if(tab_probe)next_online_probe=now+300;
    PhotoEffects look={0};int fx=s&&photo_effects&&photo_effects(&look)&&photo_effects_needed(&look)&&s->capture_supported&&s->blend_supported&&!s->fx_failed&&family<64&&(d->family_flags[family]&VK_QUEUE_GRAPHICS_BIT);
    uint32_t menu_width=MENU_W,menu_height=MENU_H;
    if(s&&menu_extent)menu_extent(s->extent.width,s->extent.height,&menu_width,&menu_height);
    uint32_t overlay_x=s?(s->extent.width-menu_width)/2:0,overlay_y=s?(s->extent.height-menu_height)/2:0;
    if(s&&overlay_position)overlay_position(s->extent.width,s->extent.height,&overlay_x,&overlay_y);
    if(s&&(overlay_x>s->extent.width-menu_width||overlay_y>s->extent.height-menu_height)){overlay_x=(s->extent.width-menu_width)/2;overlay_y=(s->extent.height-menu_height)/2;}
    uint32_t menu_bytes=menu_width*menu_height*4;
    int draw=s&&menu_width&&menu_height&&menu_width<=s->extent.width&&menu_height<=s->extent.height&&render_menu(NULL,0);
    if(debug_log_on()){
        static const char *previous;
        const char *state=!s?"unknown swapchain":!s->supported?"unsupported swapchain":s->failed?"swapchain setup failed":
            index>=s->count?"image index out of range":family==UINT32_MAX?"presenting on an unknown queue":"ready to draw";
        if(state!=previous){previous=state;debug_logf("vulkan","Presenting: %s, queue family=%u flags=0x%x",state,family,family<64?(unsigned)d->family_flags[family]:0u);}
    }
    if(!s||!s->supported||s->failed||index>=s->count||family==UINT32_MAX||(!draw&&!readback&&!probe&&!fx&&!tab_probe)){
        if(capture&&screenshot_result)screenshot_result(FALSE);
        ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);
    }
    if(!s->ready&&!initialize_swap(d,s,family)){
        if(capture&&screenshot_result)screenshot_result(FALSE);
        ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);
    }
    Frame *f=&s->frames[index];
    if(d->WaitForFences(d->device,1,&f->fence,VK_TRUE,UINT64_MAX)!=VK_SUCCESS){
        if(capture&&screenshot_result)screenshot_result(FALSE);
        ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);
    }
    probe_collect(d,s,(int)index);
    int blend_mode=(draw&&overlay_blend&&s->blend_supported&&!s->blend_failed&&family<64&&(d->family_flags[family]&VK_QUEUE_GRAPHICS_BIT)&&menu_bytes<=32u*1024*1024)?(int)overlay_blend():0;
    int blend=blend_mode!=0;
    if(blend&&!s->blend_ready)blend=initialize_blend(d,s);
    VkDeviceSize upload_bytes=blend?(VkDeviceSize)menu_bytes*4+96:menu_bytes;
    uint64_t frame_id=draw&&menu_frame_id?menu_frame_id():0;
    int unchanged=draw&&frame_id&&f->uploaded.id==frame_id&&f->uploaded.width==menu_width&&f->uploaded.height==menu_height&&
        f->uploaded.x==overlay_x&&f->uploaded.y==overlay_y&&f->uploaded.blend==blend;
    if(draw&&!unchanged){f->uploaded.id=0;draw=ensure_upload(d,f,upload_bytes)&&render_menu(f->pixels,menu_bytes);}
    int upload=draw&&!unchanged;
#ifdef PHOTO_BLEND_GPU_TEST
    upload_test_skipped+=unchanged;
#endif
    int scrim_mode=0;float scrim_rgba[4]={0.0035f,0.0050f,0.0100f,0.50f};
    if(blend&&blend_mode>=2&&overlay_scrim){
        scrim_mode=1;
        if(!overlay_scrim(&scrim_mode,scrim_rgba))scrim_mode=0;
    }
    if(upload&&blend){
#ifdef PHOTO_BLEND_GPU_TEST
    LARGE_INTEGER start,stop,frequency;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start);
#endif
    prepare_blend(d,s,f,menu_width,menu_height,overlay_x,overlay_y,scrim_mode==2);
#ifdef PHOTO_BLEND_GPU_TEST
    QueryPerformanceCounter(&stop);printf("Photo panel CPU prepare: %.3f ms\n",1000.0*(stop.QuadPart-start.QuadPart)/frequency.QuadPart);
#endif
    }
    PhotoEffectConstants effect_constants={0};
    if(fx&&(!s->fx_trace_stage||s->fx_trace_filter!=look.preset)){char line[140];snprintf(line,sizeof(line),"Photo GPU pass requested: filter=%d size=%ux%u format=%d",look.preset,s->extent.width,s->extent.height,s->format);log_line(line);s->fx_trace_stage=1;s->fx_trace_filter=look.preset;}
    if(!fx)s->fx_trace_stage=0;
    if(fx&&!s->fx_ready)fx=initialize_effects(d,s);
    if(fx)fx=prepare_effects(d,s,f,&look,&effect_constants);
    if(fx&&s->fx_trace_stage==1){log_line("Photo GPU resources prepared.");s->fx_trace_stage=2;}

    /* Include-overlay captures must read the final GPU result: the full-screen
       scrim/grid is not part of the CPU menu raster. Keep a separate clean
       buffer only when the startup recognizer also needs this frame. */
    int capture_presented=capture&&include_overlay&&draw;
    Capture shot={0};
    if(capture&&(!s->capture_supported||!allocate_capture(d,s,&shot))){
        free_capture(d,&shot);if(screenshot_result)screenshot_result(FALSE);capture=readback=capture_presented=0;
    }
    if(probe&&!probe_ready(d,&s->startup_probe,(uint64_t)s->extent.width*s->extent.height*4))probe=0;
    if(tab_probe&&!probe_ready(d,&s->tab_probe,28))tab_probe=0;
    if(!draw&&!readback&&!probe&&!fx&&!tab_probe){ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);}
    if(upload&&!blend&&(s->format==VK_FORMAT_R8G8B8A8_UNORM||s->format==VK_FORMAT_R8G8B8A8_SRGB)){
        unsigned char *p=f->pixels;for(size_t i=0;i<menu_bytes;i+=4){unsigned char b=p[i];p[i]=p[i+2];p[i+2]=b;}
    }
    if(upload&&!blend&&s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32)
        pack_a2b10g10r10(f->pixels,(size_t)menu_width*menu_height);
    if(upload)memcpy(f->mapped,f->pixels,(SIZE_T)upload_bytes);
    if(upload&&!blend&&s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32)
        unpack_a2b10g10r10(f->pixels,(size_t)menu_width*menu_height);
    if(upload&&!f->coherent){VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
        .memory=f->memory,.size=VK_WHOLE_SIZE};d->FlushMappedMemoryRanges(d->device,1,&range);}
    if(upload){f->uploaded.id=frame_id;f->uploaded.width=menu_width;f->uploaded.height=menu_height;f->uploaded.x=overlay_x;f->uploaded.y=overlay_y;f->uploaded.blend=blend;}
    d->ResetCommandBuffer(f->command,0);
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    VkResult result=d->BeginCommandBuffer(f->command,&begin);
    if(result!=VK_SUCCESS){s->failed=1;free_capture(d,&shot);if(capture&&screenshot_result)screenshot_result(FALSE);ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);}
    VkImageLayout current_layout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkImageLayout overlay_layout=blend?VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    int copy_source=fx||readback||probe||tab_probe;
    image_transition(d,s,f,index,current_layout,copy_source?VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:overlay_layout);current_layout=copy_source?VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:overlay_layout;
    if(probe){
        VkBufferImageCopy regions[STARTUP_PROBE_REGIONS];uint32_t count=startup_probe_regions(s->extent,regions);
        d->CmdCopyImageToBuffer(f->command,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,s->startup_probe.buffer.buffer,count,regions);
        host_read_barrier(d,f,s->startup_probe.buffer.buffer);
    }
    if(capture&&!fx&&!capture_presented)record_readback(d,s,f,index,shot.buffer);
    if(tab_probe){
#if OVERLAY_GAME==6
        uint32_t y=(uint32_t)((uint64_t)s->extent.height*72/1440);
        for(uint32_t i=0;i<7;++i){
            VkBufferImageCopy sample={.bufferOffset=i*4,.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
                .imageOffset={(int32_t)((uint64_t)s->extent.width*(670+i*10)/2560),(int32_t)y,0},.imageExtent={1,1,1}};
            d->CmdCopyImageToBuffer(f->command,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,s->tab_probe.buffer.buffer,1,&sample);
        }
#else
        uint32_t y=(uint32_t)((uint64_t)s->extent.height*420/1440);
        for(uint32_t i=0;i<6;++i){
            VkBufferImageCopy sample={.bufferOffset=i*4,.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
                .imageOffset={(int32_t)((uint64_t)s->extent.width*(460+i*28)/2560),(int32_t)y,0},.imageExtent={1,1,1}};
            d->CmdCopyImageToBuffer(f->command,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,s->tab_probe.buffer.buffer,1,&sample);
        }
        VkBufferImageCopy badge={.bufferOffset=24,.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
            .imageOffset={(int32_t)((uint64_t)s->extent.width*1178/2560),(int32_t)((uint64_t)s->extent.height*252/1440),0},.imageExtent={1,1,1}};
        d->CmdCopyImageToBuffer(f->command,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,s->tab_probe.buffer.buffer,1,&badge);
#endif
        host_read_barrier(d,f,s->tab_probe.buffer.buffer);
    }
    if(fx){draw_effects(d,s,f,index,&effect_constants);current_layout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        if(capture&&!capture_presented){image_transition(d,s,f,index,current_layout,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);current_layout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;record_readback(d,s,f,index,shot.buffer);}}
    if(draw&&(fx||current_layout!=overlay_layout)){image_transition(d,s,f,index,current_layout,overlay_layout);current_layout=overlay_layout;}
    VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
        .imageOffset={(int32_t)overlay_x,(int32_t)overlay_y,0},
        .imageExtent={menu_width,menu_height,1}};
    if(draw){
        if(blend)draw_blend(d,s,f,index,menu_width,menu_height,overlay_x,overlay_y,scrim_mode>0,scrim_rgba);
        else d->CmdCopyBufferToImage(f->command,f->buffer,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
    }
#ifdef PHOTO_BLEND_GPU_TEST
    Capture alpha_check={0};unsigned char alpha_sample[4]={0};int have_alpha_sample=0;
    if(draw&&blend&&allocate_capture(d,s,&alpha_check)){
        VkImageMemoryBarrier test_barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=s->images[index],.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};test_barrier.oldLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;test_barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;test_barrier.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;test_barrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        d->CmdPipelineBarrier(f->command,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&test_barrier);
        VkBufferImageCopy all={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={s->extent.width,s->extent.height,1}};
        d->CmdCopyImageToBuffer(f->command,s->images[index],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,alpha_check.buffer,1,&all);
        test_barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;test_barrier.newLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;test_barrier.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;test_barrier.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        d->CmdPipelineBarrier(f->command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,0,0,NULL,0,NULL,1,&test_barrier);
        VkBufferMemoryBarrier host_check={.sType=VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.buffer=alpha_check.buffer,.size=VK_WHOLE_SIZE};
        d->CmdPipelineBarrier(f->command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&host_check,0,NULL);
    }
#endif
    if(capture_presented&&readback){
        image_transition(d,s,f,index,current_layout,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        current_layout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        record_readback(d,s,f,index,shot.buffer);
    }
    image_transition(d,s,f,index,current_layout,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    result=d->EndCommandBuffer(f->command);
    if(result!=VK_SUCCESS){s->failed=1;free_capture(d,&shot);if(capture&&screenshot_result)screenshot_result(FALSE);ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);}
    VkPipelineStageFlags *stages=NULL;
    if(info->waitSemaphoreCount){
        stages=HeapAlloc(GetProcessHeap(),0,info->waitSemaphoreCount*sizeof(*stages));
        if(!stages){free_capture(d,&shot);if(capture&&screenshot_result)screenshot_result(FALSE);ReleaseSRWLockExclusive(&guard);return d->QueuePresentKHR(queue,info);}
        for(uint32_t i=0;i<info->waitSemaphoreCount;++i)stages[i]=(blend||fx)?VK_PIPELINE_STAGE_ALL_COMMANDS_BIT:VK_PIPELINE_STAGE_TRANSFER_BIT;
    }
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=info->waitSemaphoreCount,
        .pWaitSemaphores=info->pWaitSemaphores,.pWaitDstStageMask=stages,.commandBufferCount=1,
        .pCommandBuffers=&f->command,.signalSemaphoreCount=1,.pSignalSemaphores=&f->semaphore};
    d->ResetFences(d->device,1,&f->fence);
    result=d->QueueSubmit(queue,1,&submit,f->fence);HeapFree(GetProcessHeap(),0,stages);
    if(result!=VK_SUCCESS){s->failed=1;free_capture(d,&shot);if(capture&&screenshot_result)screenshot_result(FALSE);ReleaseSRWLockExclusive(&guard);return result;}
    if(probe){s->startup_probe.pending=1;s->startup_probe.frame=index;}
    if(tab_probe){s->tab_probe.pending=1;s->tab_probe.frame=index;}
#ifdef PHOTO_BLEND_GPU_TEST
    if(alpha_check.mapped){
        if(d->WaitForFences(d->device,1,&f->fence,VK_TRUE,UINT64_MAX)==VK_SUCCESS){
            if(!alpha_check.coherent){VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=alpha_check.memory,.size=VK_WHOLE_SIZE};d->InvalidateMappedMemoryRanges(d->device,1,&range);}
            unsigned char *pixel=(unsigned char*)alpha_check.mapped+((size_t)(overlay_y+menu_height/2)*s->extent.width+overlay_x+8)*4;
            float *source=(float*)f->pixels+((size_t)(menu_height/2)*menu_width+8)*4;
            const float clear[]={.04f,.06f,.09f};int ok=1;
            if(!fx)for(int channel=0;channel<3;++channel){int at=(s->format==VK_FORMAT_R8G8B8A8_UNORM||s->format==VK_FORMAT_R8G8B8A8_SRGB)?channel:2-channel;float expected=source[channel]*source[3]+clear[channel]*(1-source[3]);if(s->format==VK_FORMAT_B8G8R8A8_SRGB||s->format==VK_FORMAT_R8G8B8A8_SRGB)expected=expected<=.0031308f?expected*12.92f:1.055f*powf(expected,1.f/2.4f)-.055f;if(fabsf(pixel[at]/255.f-expected)>.012f)ok=0;}
            memcpy(alpha_sample,pixel,4);have_alpha_sample=1;
            if(ok)blend_test_passed++;else blend_test_failed++;
        }else blend_test_failed++;
        free_capture(d,&alpha_check);
    }
#endif
    if(readback){
        BOOL saved=FALSE;PWSTR path=NULL;
        if(d->WaitForFences(d->device,1,&f->fence,VK_TRUE,UINT64_MAX)==VK_SUCCESS){
            if(!shot.coherent){VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=shot.memory,.size=VK_WHOLE_SIZE};
                d->InvalidateMappedMemoryRanges(d->device,1,&range);}
            if(s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32){
                unpack_a2b10g10r10(shot.mapped,(size_t)s->extent.width*s->extent.height);
            }
            int rgba=s->format==VK_FORMAT_R8G8B8A8_UNORM||s->format==VK_FORMAT_R8G8B8A8_SRGB;
            if(capture){
                int composed=capture_presented||!include_overlay||!draw||screenshot_overlay_compose(shot.mapped,s->extent.width,s->extent.height,f->pixels,menu_width,menu_height,overlay_x,overlay_y,blend,rgba,s->format==VK_FORMAT_R8G8B8A8_SRGB||s->format==VK_FORMAT_B8G8R8A8_SRGB);
#ifdef PHOTO_BLEND_GPU_TEST
                if(composed&&include_overlay&&draw&&blend&&have_alpha_sample){unsigned char *pixel=(unsigned char*)shot.mapped+((size_t)(overlay_y+menu_height/2)*s->extent.width+overlay_x+8)*4;for(int channel=0;channel<3;++channel)if(abs((int)pixel[channel]-(int)alpha_sample[channel])>2)blend_test_failed++;}
#endif
                if(composed)saved=menu_save_png_path(self,s->extent.width,s->extent.height,shot.mapped,rgba,&path);
            }
        }
        if(capture)log_line(saved?(include_overlay?"Game frame with overlay saved as PNG.":"Clean pre-overlay game frame saved as PNG."):"PNG screenshot failed.");
        free_capture(d,&shot);if(capture&&screenshot_result_path)screenshot_result_path(saved,path);else if(capture&&screenshot_result)screenshot_result(saved);
        if(path)CoTaskMemFree(path);
    }
    VkPresentInfoKHR present=*info;present.waitSemaphoreCount=1;present.pWaitSemaphores=&f->semaphore;
    if(draw&&!s->logged){log_line("Menu drawn directly into a presented game frame.");s->logged=1;}
    if(fx&&s->fx_trace_stage==2){log_line("Photo GPU commands submitted.");s->fx_trace_stage=3;}
    result=d->QueuePresentKHR(queue,&present);
    if(fx&&s->fx_trace_stage==3){char line[90];snprintf(line,sizeof(line),"Photo GPU frame presented: result=%d",result);log_line(line);s->fx_trace_stage=4;}

    ReleaseSRWLockExclusive(&guard);return result;
}
static VkResult VKAPI_CALL menu_create_swap(VkDevice device,const VkSwapchainCreateInfoKHR *info,const VkAllocationCallbacks *alloc,VkSwapchainKHR *out){
    Device *d=device_for(device);if(!d)return VK_ERROR_INITIALIZATION_FAILED;
    VkSwapchainCreateInfoKHR create=*info;
    VkSurfaceCapabilitiesKHR caps;
    int have_caps=d->surface_caps&&d->surface_caps(d->physical,info->surface,&caps)==VK_SUCCESS;
    if(have_caps&&(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_SRC_BIT)&&!(info->flags&VK_SWAPCHAIN_CREATE_PROTECTED_BIT_KHR))
        create.imageUsage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if(have_caps&&(caps.supportedUsageFlags&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))create.imageUsage|=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if(have_caps&&(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT)&&!(info->flags&VK_SWAPCHAIN_CREATE_PROTECTED_BIT_KHR))create.imageUsage|=VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VkResult result=d->CreateSwapchainKHR(device,&create,alloc,out);
    debug_logf("vulkan","Swapchain: result=%d %ux%u format=%d usage=0x%x requested=0x%x surface_usage=0x%x images>=%u layers=%u present_mode=%d flags=0x%x",result,
        info->imageExtent.width,info->imageExtent.height,info->imageFormat,(unsigned)create.imageUsage,(unsigned)info->imageUsage,
        have_caps?(unsigned)caps.supportedUsageFlags:0u,info->minImageCount,info->imageArrayLayers,info->presentMode,(unsigned)info->flags);
    if(result!=VK_SUCCESS)return result;
    AcquireSRWLockExclusive(&guard);
    for(int i=0;i<MAX_SWAPS;++i)if(!d->swaps[i].swap){
        Swap *s=&d->swaps[i];s->swap=*out;s->extent=info->imageExtent;s->format=info->imageFormat;
        uint32_t count=0;d->GetSwapchainImagesKHR(device,*out,&count,NULL);
        if(count>0&&count<=MAX_IMAGES){s->count=count;d->GetSwapchainImagesKHR(device,*out,&s->count,s->images);}
        s->supported=s->count&&s->extent.width>=320&&s->extent.height>=240&&
            (create.imageUsage&VK_IMAGE_USAGE_TRANSFER_DST_BIT)&&info->imageArrayLayers==1&&
            (s->format==VK_FORMAT_B8G8R8A8_UNORM||s->format==VK_FORMAT_B8G8R8A8_SRGB||
             s->format==VK_FORMAT_R8G8B8A8_UNORM||s->format==VK_FORMAT_R8G8B8A8_SRGB||
             s->format==VK_FORMAT_A2B10G10R10_UNORM_PACK32);
        bind_menu();if(s->supported&&mark_active)mark_active();
        s->blend_supported=(create.imageUsage&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)!=0;
        s->capture_supported=s->supported&&(create.imageUsage&VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        if(screenshot_capability)screenshot_capability(s->capture_supported);
        if(s->supported)log_line("Supported game swapchain captured.");
        else {char line[200];snprintf(line,sizeof(line),"Unsupported swapchain: format=%u usage=%u requested=%u caps=%u images=%u size=%ux%u layers=%u.",(unsigned)s->format,(unsigned)create.imageUsage,(unsigned)info->imageUsage,have_caps?(unsigned)caps.supportedUsageFlags:0u,s->count,s->extent.width,s->extent.height,info->imageArrayLayers);log_line(line);}
        break;
    }
    ReleaseSRWLockExclusive(&guard);return result;
}
static void VKAPI_CALL menu_destroy_swap(VkDevice device,VkSwapchainKHR swap,const VkAllocationCallbacks *alloc){
    Device *d=device_for(device);if(!d)return;
    AcquireSRWLockExclusive(&guard);
    for(int i=0;i<MAX_SWAPS;++i)if(d->swaps[i].swap==swap){
        if(d->swaps[i].ready)d->DeviceWaitIdle(device);
        cleanup_swap(d,&d->swaps[i]);memset(&d->swaps[i],0,sizeof(Swap));break;
    }
    ReleaseSRWLockExclusive(&guard);d->DestroySwapchainKHR(device,swap,alloc);
}
static void remember_queue(Device *d,VkQueue queue,uint32_t family){
    if(!queue)return;
    for(uint32_t i=0;i<d->queue_count;++i)if(d->queues[i].queue==queue)return;
    if(d->queue_count<16){uint32_t n=d->queue_count++;d->queues[n].queue=queue;d->queues[n].family=family;}
}
static void VKAPI_CALL menu_get_queue(VkDevice device,uint32_t family,uint32_t index,VkQueue *out){
    Device *d=device_for(device);if(!d)return;d->GetDeviceQueue(device,family,index,out);remember_queue(d,*out,family);
}
static void VKAPI_CALL menu_get_queue2(VkDevice device,const VkDeviceQueueInfo2 *info,VkQueue *out){
    Device *d=device_for(device);if(!d||!d->GetDeviceQueue2)return;d->GetDeviceQueue2(device,info,out);remember_queue(d,*out,info->queueFamilyIndex);
}
static void VKAPI_CALL menu_destroy_device(VkDevice device,const VkAllocationCallbacks *alloc){
    Device *d=device_for(device);if(!d)return;d->DeviceWaitIdle(device);
    for(int i=0;i<MAX_SWAPS;++i)if(d->swaps[i].swap)cleanup_swap(d,&d->swaps[i]);
    PFN_vkDestroyDevice destroy=d->DestroyDevice;memset(d,0,sizeof(*d));destroy(device,alloc);
}
static VkResult VKAPI_CALL menu_create_device(VkPhysicalDevice physical,const VkDeviceCreateInfo *info,const VkAllocationCallbacks *alloc,VkDevice *out){
    VkLayerDeviceCreateInfo *link=(VkLayerDeviceCreateInfo *)info->pNext;
    PFN_vkSetDeviceLoaderData set_data=NULL;
    for(const VkLayerDeviceCreateInfo *p=link;p;p=p->pNext)
        if(p->sType==VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO&&p->function==VK_LOADER_DATA_CALLBACK)set_data=p->u.pfnSetDeviceLoaderData;
    while(link&&(link->sType!=VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO||link->function!=VK_LAYER_LINK_INFO))link=(VkLayerDeviceCreateInfo *)link->pNext;
    if(!link)return VK_ERROR_INITIALIZATION_FAILED;
    PFN_vkGetInstanceProcAddr gipa=link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    PFN_vkGetDeviceProcAddr gdpa=link->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    link->u.pLayerInfo=link->u.pLayerInfo->pNext;
    PFN_vkCreateDevice create=(PFN_vkCreateDevice)gipa(instance,"vkCreateDevice");
    VkResult result=create(physical,info,alloc,out);
    if(debug_log_on()){
        VkPhysicalDeviceProperties gpu={0};PFN_vkGetPhysicalDeviceProperties describe=(PFN_vkGetPhysicalDeviceProperties)gipa(instance,"vkGetPhysicalDeviceProperties");
        if(describe)describe(physical,&gpu);
        debug_logf("vulkan","Device: result=%d gpu=%.100s vendor=0x%x driver=0x%x api=%u.%u.%u extensions=%u queues=%u",result,gpu.deviceName,gpu.vendorID,gpu.driverVersion,
            VK_VERSION_MAJOR(gpu.apiVersion),VK_VERSION_MINOR(gpu.apiVersion),VK_VERSION_PATCH(gpu.apiVersion),info->enabledExtensionCount,info->queueCreateInfoCount);
    }
    if(result!=VK_SUCCESS)return result;
    Device *d=NULL;for(int i=0;i<MAX_DEVICES;++i)if(!devices[i].device){d=&devices[i];break;}
    if(!d){((PFN_vkDestroyDevice)gdpa(*out,"vkDestroyDevice"))(*out,alloc);return VK_ERROR_TOO_MANY_OBJECTS;}
    d->device=*out;d->key=*(void **)*out;d->gdpa=gdpa;d->set_data=set_data;d->physical=physical;
    d->surface_caps=(PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR)gipa(instance,"vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    VkQueueFamilyProperties families[64];uint32_t family_count=64;((PFN_vkGetPhysicalDeviceQueueFamilyProperties)gipa(instance,"vkGetPhysicalDeviceQueueFamilyProperties"))(physical,&family_count,families);for(uint32_t i=0;i<family_count&&i<64;++i)d->family_flags[i]=families[i].queueFlags;
#define LOAD(n) d->n=(PFN_vk##n)gdpa(*out,"vk" #n);
    DEVICE_PROCS(LOAD)
#undef LOAD
    ((PFN_vkGetPhysicalDeviceMemoryProperties)gipa(instance,"vkGetPhysicalDeviceMemoryProperties"))(physical,&d->memory);
    log_line("Vulkan device dispatch captured.");return result;
}
static VkResult VKAPI_CALL menu_create_instance(const VkInstanceCreateInfo *info,const VkAllocationCallbacks *alloc,VkInstance *out){
    static INIT_ONCE debug_once=INIT_ONCE_STATIC_INIT;InitOnceExecuteOnce(&debug_once,start_debug_log,NULL,NULL);
    bind_menu(); /* Explicit core path, outside DllMain; system VERSION.dll may already be loaded. */
    VkLayerInstanceCreateInfo *link=(VkLayerInstanceCreateInfo *)info->pNext;
    while(link&&(link->sType!=VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO||link->function!=VK_LAYER_LINK_INFO))link=(VkLayerInstanceCreateInfo *)link->pNext;
    if(!link)return VK_ERROR_INITIALIZATION_FAILED;
    next_gipa=link->u.pLayerInfo->pfnNextGetInstanceProcAddr;next_phys=link->u.pLayerInfo->pfnNextGetPhysicalDeviceProcAddr;
    link->u.pLayerInfo=link->u.pLayerInfo->pNext;
    PFN_vkCreateInstance create=(PFN_vkCreateInstance)next_gipa(VK_NULL_HANDLE,"vkCreateInstance");
    VkResult result=create(info,alloc,out);
    debug_logf("vulkan","Instance: result=%d api=0x%x engine=%.60s layers=%u extensions=%u",result,info->pApplicationInfo?info->pApplicationInfo->apiVersion:0u,
        info->pApplicationInfo&&info->pApplicationInfo->pEngineName?info->pApplicationInfo->pEngineName:"none",info->enabledLayerCount,info->enabledExtensionCount);
    if(result==VK_SUCCESS){instance=*out;log_line("Vulkan menu layer attached to game instance.");}return result;
}
static void VKAPI_CALL menu_destroy_instance(VkInstance inst,const VkAllocationCallbacks *alloc){
    ((PFN_vkDestroyInstance)next_gipa(inst,"vkDestroyInstance"))(inst,alloc);instance=VK_NULL_HANDLE;
}
__declspec(dllexport) PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice device,const char *name){
    if(!strcmp(name,"vkGetDeviceProcAddr"))return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
    if(!strcmp(name,"vkQueuePresentKHR"))return (PFN_vkVoidFunction)menu_present;
    if(!strcmp(name,"vkCreateSwapchainKHR"))return (PFN_vkVoidFunction)menu_create_swap;
    if(!strcmp(name,"vkDestroySwapchainKHR"))return (PFN_vkVoidFunction)menu_destroy_swap;
    if(!strcmp(name,"vkGetDeviceQueue"))return (PFN_vkVoidFunction)menu_get_queue;
    if(!strcmp(name,"vkGetDeviceQueue2"))return (PFN_vkVoidFunction)menu_get_queue2;
    if(!strcmp(name,"vkDestroyDevice"))return (PFN_vkVoidFunction)menu_destroy_device;
    Device *d=device_for(device);return d?d->gdpa(device,name):NULL;
}
__declspec(dllexport) PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance inst,const char *name){
    if(!strcmp(name,"vkGetInstanceProcAddr"))return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
    if(!strcmp(name,"vkGetDeviceProcAddr"))return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
    if(!strcmp(name,"vkCreateInstance"))return (PFN_vkVoidFunction)menu_create_instance;
    if(!strcmp(name,"vkDestroyInstance"))return (PFN_vkVoidFunction)menu_destroy_instance;
    if(!strcmp(name,"vkCreateDevice"))return (PFN_vkVoidFunction)menu_create_device;
    if(!strcmp(name,"vkQueuePresentKHR"))return (PFN_vkVoidFunction)menu_present;
    if(!strcmp(name,"vkCreateSwapchainKHR"))return (PFN_vkVoidFunction)menu_create_swap;
    if(!strcmp(name,"vkDestroySwapchainKHR"))return (PFN_vkVoidFunction)menu_destroy_swap;
    if(!strcmp(name,"vkGetDeviceQueue"))return (PFN_vkVoidFunction)menu_get_queue;
    if(!strcmp(name,"vkGetDeviceQueue2"))return (PFN_vkVoidFunction)menu_get_queue2;
    if(!strcmp(name,"vkDestroyDevice"))return (PFN_vkVoidFunction)menu_destroy_device;
    return next_gipa?next_gipa(inst,name):NULL;
}
static PFN_vkVoidFunction VKAPI_CALL physical_proc(VkInstance inst,const char *name){return next_phys?next_phys(inst,name):next_gipa(inst,name);}
VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *v){
    if(v->loaderLayerInterfaceVersion<2)return VK_ERROR_INITIALIZATION_FAILED;
    v->loaderLayerInterfaceVersion=2;v->pfnGetInstanceProcAddr=vkGetInstanceProcAddr;
    v->pfnGetDeviceProcAddr=vkGetDeviceProcAddr;v->pfnGetPhysicalDeviceProcAddr=physical_proc;return VK_SUCCESS;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH){self=dll;DisableThreadLibraryCalls(dll);}return TRUE;}
