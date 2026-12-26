#define COMMUNITY_LINKS_NO_NETWORK
#include "../src/community_links.h"
#include <stdio.h>
#include <stdlib.h>
/* CHECK() disappears in optimized builds, so check explicitly. */
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
int main(void){
    char out[96];
    CHECK(community_parse_discord("{\n  \"discord\": \"https://discord.gg/PMCsRUtJSA\"\n}\n",out,sizeof(out))&&!strcmp(out,"https://discord.gg/PMCsRUtJSA"));
    CHECK(community_parse_discord("{\"discord\":\"https://discord.com/invite/abc-12\"}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"discord\":\"https://evil.example/discord.gg/x\"}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"discord\":\"https://discord.gg/x?y=1\"}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"discord\":\"http://discord.gg/abcd\"}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"discord\":\"https://discord.gg/\"}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"other\":1}",out,sizeof(out)));
    CHECK(!community_parse_discord("{\"discord\":\"https://discord.gg/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}",out,sizeof(out)));
    CHECK(community_valid_invite("https://discord.gg/PMCsRUtJSA"));
    /* The built-in fallback and links.json must name the same invite. */
    FILE *f=fopen("links.json","rb");CHECK(f);char text[512]={0};CHECK(fread(text,1,sizeof(text)-1,f)>0);fclose(f);
    CHECK(community_parse_discord(text,out,sizeof(out)));
    wchar_t wide[96];MultiByteToWideChar(CP_UTF8,0,out,-1,wide,96);CHECK(!wcscmp(wide,COMMUNITY_DISCORD_FALLBACK));
    puts("PASS: Discord invite from links.json is validated, and matches the built-in fallback.");
    return 0;
}
