#ifndef UFC6_COMMUNITY_LINKS_H
#define UFC6_COMMUNITY_LINKS_H
/* The Discord invite can change after release. Installed overlays read the current one from
   links.json on GitHub when the button is pressed, and fall back to the built-in invite.
   Only Discord invite links are accepted, so an edit to that file cannot open anything else. */
#include <windows.h>
#include <string.h>
#include <wchar.h>

#define COMMUNITY_DISCORD_FALLBACK L"https://discord.gg/PMCsRUtJSA"
#define COMMUNITY_LINKS_HOST L"raw.githubusercontent.com"
#define COMMUNITY_LINKS_PATH L"/thyaguster/ufc6-parsectagon-overlay/main/links.json"

static int community_valid_invite(const char *url){
    static const char *prefixes[]={"https://discord.gg/","https://discord.com/invite/"};
    for(size_t p=0;p<2;++p){
        size_t n=strlen(prefixes[p]);
        if(strncmp(url,prefixes[p],n))continue;
        size_t len=0;
        for(const char *c=url+n;*c;++c,++len){
            if(!((*c>='a'&&*c<='z')||(*c>='A'&&*c<='Z')||(*c>='0'&&*c<='9')||*c=='-'))return 0;
        }
        return len>=2&&len<=32;
    }
    return 0;
}

/* Finds "discord": "<url>" in the JSON text. Returns 1 and fills out when the value is a valid invite. */
static int community_parse_discord(const char *json,char *out,size_t capacity){
    const char *key=strstr(json,"\"discord\"");
    if(!key)return 0;
    const char *colon=strchr(key+9,':');
    if(!colon)return 0;
    const char *start=colon+1;
    while(*start==' '||*start=='\t'||*start=='\r'||*start=='\n')++start;
    if(*start!='"')return 0;
    const char *end=strchr(++start,'"');
    if(!end||(size_t)(end-start)>=capacity)return 0;
    memcpy(out,start,(size_t)(end-start));out[end-start]=0;
    return community_valid_invite(out);
}

#ifndef COMMUNITY_LINKS_NO_NETWORK
#include <winhttp.h>
#include <shellapi.h>
static int community_fetch_discord(char *out,size_t capacity){
    int ok=0;char body[2048];DWORD used=0;
    HINTERNET session=WinHttpOpen(L"UFC6ParsectagonOverlay/1",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,NULL,NULL,0);
    if(!session)return 0;
    WinHttpSetTimeouts(session,3000,3000,3000,3000);
    HINTERNET connection=WinHttpConnect(session,COMMUNITY_LINKS_HOST,INTERNET_DEFAULT_HTTPS_PORT,0),request=NULL;
    if(connection)request=WinHttpOpenRequest(connection,L"GET",COMMUNITY_LINKS_PATH,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);
    DWORD status=0,size=sizeof(status);
    if(request&&WinHttpSendRequest(request,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)&&WinHttpReceiveResponse(request,NULL)&&
       WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&size,NULL)&&status==200){
        for(;;){DWORD got=0;if(used>=sizeof(body)-1||!WinHttpReadData(request,body+used,(DWORD)(sizeof(body)-1-used),&got)||!got)break;used+=got;}
        body[used]=0;ok=community_parse_discord(body,out,capacity);
    }
    if(request)WinHttpCloseHandle(request);
    if(connection)WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return ok;
}
static DWORD WINAPI community_open_discord_thread(LPVOID unused){
    (void)unused;char url[96];wchar_t wide[96];
    if(community_fetch_discord(url,sizeof(url))&&MultiByteToWideChar(CP_UTF8,0,url,-1,wide,96))ShellExecuteW(NULL,L"open",wide,NULL,NULL,SW_SHOWNORMAL);
    else ShellExecuteW(NULL,L"open",COMMUNITY_DISCORD_FALLBACK,NULL,NULL,SW_SHOWNORMAL);
    return 0;
}
/* Never blocks the caller: the lookup and the browser start run on their own thread. */
static void community_open_discord(void){
    HANDLE thread=CreateThread(NULL,0,community_open_discord_thread,NULL,0,NULL);
    if(thread)CloseHandle(thread);else ShellExecuteW(NULL,L"open",COMMUNITY_DISCORD_FALLBACK,NULL,NULL,SW_SHOWNORMAL);
}
#endif
#endif
