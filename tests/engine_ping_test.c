/* SPDX-License-Identifier: GPL-2.0-only */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define ENGINE_PING_NO_NETWORK
#include "engine_ping.h"
static int failures;
#define CHECK(c,m) do{if(!(c)){printf("FAIL: %s\n",m);++failures;}}while(0)
int main(void){
    EngineIdentity id;memset(&id,0,sizeof(id));
    strcpy(id.program,"UFC 6 novo.exe");strcpy(id.version,"7.5.0.0");id.bytes=123456;
    for(int i=0;i<64;++i)id.sha256[i]="0123456789abcdef"[i%16];
    char body[1024];
    CHECK(engine_ping_body(body,sizeof(body),&id,"PORTHEON PS5 Pro 0 (1/1/0)","0.9.104"),"a readable engine makes a report");
    CHECK(strstr(body,"\"program\":\"UFC 6 novo.exe\"")&&strstr(body,"\"bytes\":123456")&&strstr(body,"\"source\":\"overlay\"")&&strstr(body,"\"overlay\":\"0.9.104\""),"the report has the engine's fields");
    strcpy(id.program,"\"x\\\"`@evil\".exe");
    CHECK(engine_ping_body(body,sizeof(body),&id,"<@1> \"q\"","0.9.104")&&!strchr(body+40,'\\')&&!strchr(body,'@')&&!strchr(body,'`')&&!strstr(body,"<"),"quotes, backslashes and mentions never reach the JSON");
    strcpy(id.sha256,"unreadable");
    CHECK(!engine_ping_body(body,sizeof(body),&id,"","0.9.104"),"an unreadable program is not reported");
    CHECK(engine_ping_valid_sha("ab00000000000000000000000000000000000000000000000000000000000000")&&!engine_ping_valid_sha("AB00000000000000000000000000000000000000000000000000000000000000"),"fingerprints are lower-case SHA-256");
    const char *list="aa\r\nbb\r\n"; 
    CHECK(engine_ping_listed(list,"bb")&&engine_ping_listed(list,"aa")&&!engine_ping_listed(list,"a")&&!engine_ping_listed(list,"cc")&&!engine_ping_listed("","aa"),"sent fingerprints are matched by whole line");
    if(!failures)printf("PASS: engine report body, character filtering, unreadable programs and the sent list.\n");
    return failures!=0;
}
