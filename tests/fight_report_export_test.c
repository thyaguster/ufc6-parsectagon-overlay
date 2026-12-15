#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fight_report_export.h"

int main(void){
    FightReportRaw raw={0};char json[2048];
    raw.value[REPORT_STATE][0]=3;
    raw.value[REPORT_RESULT_TYPE][0]=2;
    raw.value[REPORT_ONLINE_RESULT_TYPE][0]=2;
    raw.value[REPORT_ROUND][0]=1;
    raw.value[REPORT_ROUND_LENGTH][0]=1133903872u; /* 300.0f */
    raw.value[REPORT_MATCH_TIME][0]=397;
    raw.value[REPORT_ONLINE_RESULT][0]=2;
    raw.value[REPORT_ONLINE_RESULT][1]=1;
    raw.value[REPORT_KNOCKDOWNS][1]=5;
    raw.value[REPORT_SIG_ATTEMPTED][0]=13;
    raw.value[REPORT_SIG_ATTEMPTED][1]=25;
    raw.value[REPORT_SIG_LANDED][0]=2;
    raw.value[REPORT_SIG_LANDED][1]=9;
    raw.value[REPORT_TOTAL_ATTEMPTED][0]=24;
    raw.value[REPORT_TOTAL_ATTEMPTED][1]=34;
    raw.value[REPORT_TOTAL_LANDED][0]=5;
    raw.value[REPORT_TOTAL_LANDED][1]=12;
    raw.value[REPORT_TD_ATTEMPTED][1]=3;
    raw.value[REPORT_TD_LANDED][1]=1;
    raw.value[REPORT_STUNS][1]=2;
    raw.value[REPORT_CONTROL][1]=1124402339u; /* 133.018f */
    assert(fight_report_format(&raw,"01.006.000","ps5-pro",
        "550e8400-e29b-41d4-a716-446655440000",1794734106070ULL,json,sizeof(json)));
    assert(strstr(json,"\"winnerCorner\":\"red\""));
    assert(strstr(json,"\"method\":\"Submission\""));
    assert(strstr(json,"\"round\":2,\"clockSeconds\":203"));
    assert(strstr(json,"\"corner\":\"red\",\"name\":null,\"stats\":{\"knockdowns\":5"));
    assert(strstr(json,"\"totalStrikesAttempted\":34,\"totalStrikesLanded\":12"));
    assert(strstr(json,"\"controlTimeSeconds\":133"));
    assert(strstr(json,"\"corner\":\"blue\",\"name\":null,\"stats\":{\"knockdowns\":0"));
    assert(fight_report_format_result(&raw,"01.006.000","ps5-pro","result-id",1794734106070ULL,json,sizeof(json)));
    assert(strstr(json,"\"reportStage\":\"result\""));
    assert(strstr(json,"\"fightStatisticsComplete\":false"));
    assert(strstr(json,"\"winnerCorner\":\"red\""));
    assert(!strstr(json,"\"stats\""));
    raw.value[REPORT_ROUND][0]=0;
    raw.value[REPORT_MATCH_TIME][0]=194;
    assert(fight_report_format(&raw,"01.006.000","ps5-pro",
        "550e8400-e29b-41d4-a716-446655440000",1794734106070ULL,json,sizeof(json)));
    assert(strstr(json,"\"round\":1,\"clockSeconds\":106"));
    raw.value[REPORT_STATE][0]=2;
    assert(!fight_report_format(&raw,"01.006.000","ps5-pro","id",1,json,sizeof(json)));
    raw.value[REPORT_STATE][0]=3;
    raw.value[REPORT_SIG_LANDED][1]=26;
    assert(!fight_report_format(&raw,"01.006.000","ps5-pro","id",1,json,sizeof(json)));
    assert(fight_report_format_result(&raw,"01.006.000","ps5-pro","id",1,json,sizeof(json)));
    /* Overlay changes stick once active, and a new report without them is unchanged. */
    FightMods seen=FIGHT_MODS_NONE,now=FIGHT_MODS_NONE;char changes[400];
    assert(fight_mods_json(&seen,changes,sizeof(changes)));
    assert(strstr(changes,"\"infiniteStamina\":false")&&strstr(changes,"\"fightSpeedPercent\":100")&&strstr(changes,"\"assistSpeedPercent\":null"));
    now.stamina=1;now.ruleset=2;now.speed_percent=50;now.assist_speed_percent=100;fight_mods_merge(&seen,&now);
    now=(FightMods)FIGHT_MODS_NONE;now.no_damage=1;fight_mods_merge(&seen,&now);
    assert(fight_mods_json(&seen,changes,sizeof(changes)));
    assert(strstr(changes,"\"infiniteStamina\":true,\"noDamage\":true")&&strstr(changes,"\"ruleset\":\"glass-cannon\""));
    assert(strstr(changes,"\"fightSpeedPercent\":50")&&strstr(changes,"\"assistSpeedPercent\":100"));
    assert(!fight_mods_json(&seen,changes,40));
    assert(fight_mods_json(&seen,changes,sizeof(changes)));
    fight_report_set_overlay_changes(changes);
    assert(fight_report_format_result(&raw,"01.006.000","ps5-pro","id",1,json,sizeof(json)));
    assert(strstr(json,"\"name\":null}],\"overlayChanges\":{\"infiniteStamina\":true")&&!strcmp(json+strlen(json)-3,"}}\n"));
    assert(!fight_report_format_result(&raw,"01.006.000","ps5-pro","id",1,json,400)); /* Never truncated. */
    fight_report_set_overlay_changes(NULL);
    assert(fight_report_format_result(&raw,"01.006.000","ps5-pro","id",1,json,sizeof(json))&&!strstr(json,"overlayChanges"));
    /* Automatic retries back off and then stop. */
    assert(fight_report_retry_delay(1)==15000&&fight_report_retry_delay(4)==120000&&fight_report_retry_delay(8)==300000);
    assert(!fight_report_retry_delay(9)&&!fight_report_retry_delay(0)&&!fight_report_retry_delay(1000));
    puts("Native fight report mapping: passed");
    return 0;
}
