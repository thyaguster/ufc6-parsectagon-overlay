/* Off-screen fake launcher/game for the repair helper's ordered shutdown test. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
static int launcher;
static HANDLE child;
static ULONGLONG show_at;
static wchar_t ini[MAX_PATH];
static LRESULT CALLBACK window_proc(HWND window,UINT message,WPARAM wp,LPARAM lp){
    if(message==WM_TIMER&&launcher&&WaitForSingleObject(child,0)==WAIT_OBJECT_0){
        if(!show_at)show_at=GetTickCount64()+500;
        if(GetTickCount64()>=show_at){ShowWindow(window,SW_SHOW);KillTimer(window,1);}
        return 0;
    }
    if(message==WM_CLOSE){
        if(launcher){
            /* Model Qt flushing an old in-memory value while shutting down. */
            WritePrivateProfileStringW(L"GameConfigurations",L"1\\readback_linear_images",L"false",ini);
            WritePrivateProfileStringW(L"Launcher",L"FlushedBeforeRepair",L"yes",ini);
        }
        DestroyWindow(window);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(window,message,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,LPWSTR tail,int show){
    (void)previous;(void)tail;(void)show;
    int argc;wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    wchar_t exe[MAX_PATH],directory[MAX_PATH],path[MAX_PATH];GetModuleFileNameW(NULL,exe,MAX_PATH);
    wcscpy(directory,exe);*wcsrchr(directory,L'\\')=0;
    if(argc==1){
        swprintf(path,MAX_PATH,L"%ls\\relaunched.txt",directory);HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);return 0;
    }
    if(!wcscmp(argv[1],L"record")){
        swprintf(path,MAX_PATH,L"%ls\\restarted-args.txt",directory);
        HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);if(f==INVALID_HANDLE_VALUE)return 5;
        for(int i=2;i<argc;++i){DWORD n;WriteFile(f,argv[i],(DWORD)(wcslen(argv[i])*2),&n,NULL);WriteFile(f,L"\n",2,&n,NULL);}CloseHandle(f);LocalFree(argv);return 0;
    }
    launcher=!wcscmp(argv[1],L"launcher");wchar_t local[MAX_PATH];GetEnvironmentVariableW(L"LOCALAPPDATA",local,MAX_PATH);
    swprintf(ini,MAX_PATH,L"%ls\\brotsKytyPS5\\settings\\Kyty.ini",local);
    WNDCLASSW wc={.lpfnWndProc=window_proc,.hInstance=instance,.lpszClassName=L"SouthpawAvatarFixture"};RegisterClassW(&wc);
    HWND window=CreateWindowW(wc.lpszClassName,launcher?L"Avatar launcher fixture":L"Avatar game fixture",WS_OVERLAPPEDWINDOW|WS_VISIBLE,-10000,-10000,1,1,NULL,NULL,instance,NULL);
    if(!window)return 2;
    if(launcher){
        ShowWindow(window,SW_HIDE);
        wchar_t command[MAX_PATH+30];swprintf(command,MAX_PATH+30,L"\"%ls\" game",exe);STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi;
        if(!CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,directory,&si,&pi))return 3;
        swprintf(path,MAX_PATH,L"%ls\\pids.txt",directory);FILE *f=_wfopen(path,L"w");if(!f)return 4;fprintf(f,"%lu %lu",GetCurrentProcessId(),pi.dwProcessId);fclose(f);
        CloseHandle(pi.hThread);child=pi.hProcess;SetTimer(window,1,50,NULL);
    }
    MSG message;while(GetMessageW(&message,NULL,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}LocalFree(argv);return 0;
}
