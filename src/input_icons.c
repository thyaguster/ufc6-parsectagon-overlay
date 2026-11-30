#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <stdint.h>
#include <string.h>
#include "input_icons.h"

typedef struct {
    HANDLE file;
    OVERLAPPED read;
    PHIDP_PREPARSED_DATA data;
    DWORD length,ready;
    int pending;
    uint64_t buttons;
    uint32_t axes;
    wchar_t path[1024];
    unsigned char report[512];
} SonyInput;
static volatile LONG started,sony_serial,sony_tick;

static void close_input(SonyInput *s){
    if(s->file){
        if(s->pending==1){CancelIoEx(s->file,&s->read);DWORD ignored;GetOverlappedResult(s->file,&s->read,&ignored,TRUE);}
        CloseHandle(s->file);
    }
    if(s->read.hEvent)CloseHandle(s->read.hEvent);
    if(s->data)HidD_FreePreparsedData(s->data);
    memset(s,0,sizeof(*s));
}
static int queue_read(SonyInput *s){
    ResetEvent(s->read.hEvent);s->ready=0;
    if(ReadFile(s->file,s->report,s->length,&s->ready,&s->read)){s->pending=2;return 1;}
    if(GetLastError()==ERROR_IO_PENDING){s->pending=1;return 1;}
    return 0;
}
static void enumerate_inputs(SonyInput *inputs,int count){
    /* Only run on the observer thread; driver enumeration never blocks UI. */
    RAWINPUTDEVICELIST list[128];UINT n=128;
    UINT found=GetRawInputDeviceList(list,&n,sizeof(list[0]));
    if(found==(UINT)-1)return;
    for(UINT i=0;i<found;++i){
        RID_DEVICE_INFO info={.cbSize=sizeof(info)};UINT size=sizeof(info);
        if(list[i].dwType!=RIM_TYPEHID||GetRawInputDeviceInfoW(list[i].hDevice,RIDI_DEVICEINFO,&info,&size)==(UINT)-1||
           info.hid.dwVendorId!=0x054c||info.hid.usUsagePage!=1||(info.hid.usUsage!=4&&info.hid.usUsage!=5))continue;
        wchar_t path[1024];size=1024;
        if(GetRawInputDeviceInfoW(list[i].hDevice,RIDI_DEVICENAME,path,&size)==(UINT)-1)continue;
        int duplicate=0;
        for(int k=0;k<count;++k)if(inputs[k].file&&!lstrcmpiW(inputs[k].path,path)){duplicate=1;break;}
        if(duplicate)continue;
        SonyInput *s=NULL;for(int k=0;k<count;++k)if(!inputs[k].file){s=&inputs[k];break;}
        if(!s)return;
        HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,NULL);
        if(file==INVALID_HANDLE_VALUE)continue;
        s->file=file;lstrcpynW(s->path,path,1024);HIDP_CAPS caps;
        if(!HidD_GetPreparsedData(file,&s->data)||HidP_GetCaps(s->data,&caps)!=HIDP_STATUS_SUCCESS||
           !caps.InputReportByteLength||caps.InputReportByteLength>sizeof(s->report)){close_input(s);continue;}
        s->length=caps.InputReportByteLength;s->read.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!s->read.hEvent||!queue_read(s))close_input(s);
    }
}
static DWORD WINAPI observe(void *unused){
    (void)unused;SonyInput inputs[8]={0};ULONGLONG next_scan=0;
    for(;;){
        ULONGLONG now=GetTickCount64();
        /* Enumeration only observes devices; it never changes SDL notifications. */
        if(now>=next_scan){
            enumerate_inputs(inputs,8);next_scan=now+10000;
        }
        for(int i=0;i<8;++i){SonyInput *s=&inputs[i];if(!s->file)continue;
            for(int sample=0;sample<64&&s->file;++sample){
            DWORD bytes=s->ready;
            if(s->pending==1&&!GetOverlappedResult(s->file,&s->read,&bytes,FALSE)){
                if(GetLastError()!=ERROR_IO_INCOMPLETE)close_input(s);
                break;
            }
            USAGE usages[64];ULONG n=64;int fresh=0;
            if(bytes==s->length){
                if(HidP_GetUsages(HidP_Input,9,0,usages,&n,s->data,(PCHAR)s->report,bytes)==HIDP_STATUS_SUCCESS){
                    uint64_t buttons=0;for(ULONG j=0;j<n;++j)if(usages[j]>=1&&usages[j]<=64)buttons|=UINT64_C(1)<<(usages[j]-1);
                    fresh=(buttons&~s->buttons)!=0;s->buttons=buttons;
                }
                /* Sony sticks use unsigned 8-bit desktop X/Y/Z/Rz usages.
                 * Only a new direction beyond half travel counts; motion
                 * sensors, triggers at rest and small stick drift do not. */
                const USAGE axis_usage[]={0x30,0x31,0x32,0x35};
                uint32_t axes=s->axes;
                for(unsigned a=0;a<4;++a){ULONG v=0;
                    if(HidP_GetUsageValue(HidP_Input,1,0,axis_usage[a],&v,s->data,(PCHAR)s->report,bytes)==HIDP_STATUS_SUCCESS&&v<=255){
                        axes&=~(3u<<(a*2));axes|=(v<64?1u:v>192?2u:0u)<<(a*2);
                    }
                }
                if(axes&~s->axes)fresh=1;s->axes=axes;
                ULONG hat=0;
                if(HidP_GetUsageValue(HidP_Input,1,0,0x39,&hat,s->data,(PCHAR)s->report,bytes)==HIDP_STATUS_SUCCESS){
                    uint32_t direction=hat<8?1u<<hat:0;
                    if(direction&~(s->axes>>16))fresh=1;
                    s->axes=(s->axes&0xffffu)|(direction<<16);
                }
            }
            if(fresh){InterlockedExchange(&sony_tick,(LONG)GetTickCount());InterlockedIncrement(&sony_serial);}
            s->pending=0;if(!queue_read(s))close_input(s);
            }
        }
        Sleep(15);
    }
}
void input_icons_start(void){
    if(InterlockedCompareExchange(&started,1,0))return;
    HANDLE thread=CreateThread(NULL,0,observe,NULL,0,NULL);
    if(thread)CloseHandle(thread);else InterlockedExchange(&started,0);
}
uint32_t input_icons_sony_serial(void){return (uint32_t)InterlockedCompareExchange(&sony_serial,0,0);}
int input_icons_sony_recent(uint32_t now){
    return input_icons_sony_serial()&&(uint32_t)(now-(uint32_t)InterlockedCompareExchange(&sony_tick,0,0))<200;
}
