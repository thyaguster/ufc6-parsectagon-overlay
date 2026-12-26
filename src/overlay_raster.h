/* Draws the overlay on its own thread. The game's present thread only picks up the newest
   finished frame, so changing the menu no longer costs the game a slow frame.

   A frame carries the size, position and blending it was drawn for. Until a new one is ready
   the previous frame keeps being shown with its own geometry, never with the new page's. */
typedef struct {
    void *pixels;size_t capacity;
    uint32_t width,height,x,y;
    int blend,scrim_mode;BOOL scrim;float scrim_rgba[4];
    uint64_t id; /* Changes whenever the pixels do; 0 means never drawn. */
    unsigned session;
} OverlayFrame;
typedef struct {uint32_t viewport_width,viewport_height;unsigned session,sequence;} RasterRequest;

static OverlayFrame raster_frames[3];
static SRWLOCK raster_lock=SRWLOCK_INIT; /* Guards the indexes below, the request and the sequence. */
static int raster_back=0,raster_ready=1,raster_front=2,raster_fresh;
static RasterRequest raster_request;
static unsigned raster_done;
static HANDLE raster_wake,raster_finished;
static int raster_shown; /* Present thread only: raster_front belongs to what is on screen now. */
static int raster_wanted; /* Present thread only. */
#ifdef QUIT_MENU_TEST
static int raster_async; /* Fixtures read exact pixels, so they draw directly unless they ask. */
#else
static int raster_async=1;
#endif

static void raster_layout(uint32_t viewport_width,uint32_t viewport_height,OverlayFrame *frame){
    compute_extent(viewport_width,viewport_height,&frame->width,&frame->height);
    frame->x=viewport_width>frame->width?(viewport_width-frame->width)/2:0;
    frame->y=viewport_height>frame->height?(viewport_height-frame->height)/2:0;
    compute_position(viewport_width,viewport_height,&frame->x,&frame->y);
    frame->blend=compute_blend();
    frame->scrim_mode=0;memset(frame->scrim_rgba,0,sizeof(frame->scrim_rgba));
    frame->scrim=compute_scrim(&frame->scrim_mode,frame->scrim_rgba);
}
static int raster_same_layout(const OverlayFrame *a,const OverlayFrame *b){
    return a->width==b->width&&a->height==b->height&&a->x==b->x&&a->y==b->y&&a->blend==b->blend&&
        a->scrim==b->scrim&&a->scrim_mode==b->scrim_mode&&!memcmp(a->scrim_rgba,b->scrim_rgba,sizeof(a->scrim_rgba));
}
static DWORD WINAPI raster_worker(void *unused){
    (void)unused;
    OverlayFrame last={0};uint64_t last_signature=0,next_id=0;
    for(;;){
        WaitForSingleObject(raster_wake,INFINITE);
        AcquireSRWLockShared(&raster_lock);RasterRequest request=raster_request;ReleaseSRWLockShared(&raster_lock);
        OverlayFrame *frame=&raster_frames[raster_back]; /* Only this thread touches the back frame. */
        for(int attempt=0;attempt<3;++attempt){
            uint64_t signature=menu_raster_signature();
            raster_layout(request.viewport_width,request.viewport_height,frame);
            if(last.id&&last.session==request.session&&last_signature==signature&&raster_same_layout(&last,frame))break;
            size_t bytes=(size_t)frame->width*frame->height*4;
            if(!bytes||bytes>UINT32_MAX)break;
            if(frame->capacity<bytes){
                void *pixels=HeapAlloc(GetProcessHeap(),0,bytes);if(!pixels)break;
                if(frame->pixels)HeapFree(GetProcessHeap(),0,frame->pixels);
                frame->pixels=pixels;frame->capacity=bytes;
            }
            if(!render_overlay_now(frame->pixels,(uint32_t)bytes))break;
            /* A page change while drawing could pair one page with another page's size. */
            if(attempt<2&&menu_raster_signature()!=signature)continue;
            frame->id=++next_id;frame->session=request.session;last=*frame;last_signature=signature;
            AcquireSRWLockExclusive(&raster_lock);
            int swap=raster_ready;raster_ready=raster_back;raster_back=swap;raster_fresh=1;
            ReleaseSRWLockExclusive(&raster_lock);
            break;
        }
        AcquireSRWLockExclusive(&raster_lock);raster_done=request.sequence;ReleaseSRWLockExclusive(&raster_lock);
        SetEvent(raster_finished);
    }
}
static int raster_started(void){
    static int state; /* Present thread only: 1 running, -1 unavailable. */
    if(!raster_async)return 0;
    if(!state){
        raster_wake=CreateEventW(NULL,FALSE,FALSE,NULL);raster_finished=CreateEventW(NULL,FALSE,FALSE,NULL);
        HANDLE thread=raster_wake&&raster_finished?CreateThread(NULL,0,raster_worker,NULL,0,NULL):NULL;
        state=thread?1:-1;
        if(thread)CloseHandle(thread);else log_line("Overlay drawing thread unavailable; drawing on the game thread.");
    }
    return state==1;
}
static int raster_take(unsigned sequence){
    AcquireSRWLockExclusive(&raster_lock);
    if(raster_fresh){int swap=raster_front;raster_front=raster_ready;raster_ready=swap;raster_fresh=0;}
    int finished=(int)(raster_done-sequence)>=0;
    ReleaseSRWLockExclusive(&raster_lock);
    return finished;
}

/* Layer interface. The layer calls these in order for every presented frame, from one thread at a time. */
__declspec(dllexport) void Ufc6MenuExtent(uint32_t viewport_width,uint32_t viewport_height,uint32_t *width,uint32_t *height){
    if(!raster_started()){compute_extent(viewport_width,viewport_height,width,height);return;}
    int was_wanted=raster_wanted;raster_wanted=render_overlay_now(NULL,0);raster_shown=0;
    *width=0;*height=0;
    if(!raster_wanted)return;
    AcquireSRWLockExclusive(&raster_lock);
    /* Never flash what the overlay looked like the last time it was open. */
    if(!was_wanted||raster_request.viewport_width!=viewport_width||raster_request.viewport_height!=viewport_height)++raster_request.session;
    raster_request.viewport_width=viewport_width;raster_request.viewport_height=viewport_height;
    unsigned sequence=++raster_request.sequence,session=raster_request.session;
    ReleaseSRWLockExclusive(&raster_lock);
    SetEvent(raster_wake);
    int finished=raster_take(sequence);
    /* A screenshot that includes the overlay must not save an outdated menu. */
    if(screenshot_capturing()&&InterlockedCompareExchange(&screenshot_with_overlay,0,0)){
        ULONGLONG until=GetTickCount64()+250,now;
        while(!finished&&(now=GetTickCount64())<until){WaitForSingleObject(raster_finished,(DWORD)(until-now));finished=raster_take(sequence);}
    }
    const OverlayFrame *frame=&raster_frames[raster_front];
    if(!frame->id||frame->session!=session)return;
    raster_shown=1;*width=frame->width;*height=frame->height;
}
__declspec(dllexport) void Ufc6OverlayPosition(uint32_t viewport_width,uint32_t viewport_height,uint32_t *x,uint32_t *y){
    if(!raster_started()){compute_position(viewport_width,viewport_height,x,y);return;}
    if(raster_shown){*x=raster_frames[raster_front].x;*y=raster_frames[raster_front].y;}
}
__declspec(dllexport) BOOL Ufc6OverlayBlend(void){
    if(!raster_started())return compute_blend();
    return raster_shown?raster_frames[raster_front].blend:0;
}
__declspec(dllexport) BOOL Ufc6OverlayScrim(int *mode,float *rgba){
    if(!raster_started())return compute_scrim(mode,rgba);
    const OverlayFrame *frame=&raster_frames[raster_front];
    if(!raster_shown||!frame->scrim)return FALSE;
    if(mode)*mode=frame->scrim_mode;
    if(rgba)memcpy(rgba,frame->scrim_rgba,sizeof(frame->scrim_rgba));
    return TRUE;
}
/* Identifies the frame's pixels so the layer can skip uploading them again. 0: unknown, always upload. */
__declspec(dllexport) uint64_t Ufc6MenuFrameId(void){return raster_started()&&raster_shown?raster_frames[raster_front].id:0;}
__declspec(dllexport) BOOL Ufc6RenderMenu(void *destination,uint32_t size){
    if(!raster_started())return render_overlay_now(destination,size);
    if(!raster_shown)return FALSE;
    if(!destination)return TRUE;
    const OverlayFrame *frame=&raster_frames[raster_front];size_t bytes=(size_t)frame->width*frame->height*4;
    if(size<bytes)return FALSE;
    memcpy(destination,frame->pixels,bytes);return TRUE;
}
#ifdef QUIT_MENU_TEST
__declspec(dllexport) void MenuTestAsyncRaster(int enabled){raster_async=enabled!=0;}
/* 1 when the drawing thread has handled the newest request and its frame has been taken. */
__declspec(dllexport) int MenuTestRasterIdle(void){
    AcquireSRWLockShared(&raster_lock);int idle=raster_done==raster_request.sequence&&!raster_fresh;ReleaseSRWLockShared(&raster_lock);
    return idle;
}
#endif
