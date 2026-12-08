#include "menu_state.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
static int change(MenuState *s,int id,uint32_t button){s->page=PAGE_SETTINGS;s->selection=id;s->armed=1;return menu_button(s,button,1);}
int main(void){
    MenuState s={.visible=1,.layout_style=LAYOUT_CLASSIC};
    assert(change(&s,SETTING_FIGHT_RULESET,PAD_RIGHT)==MENU_FIGHT_RULESET_CHANGED);
    assert(s.fight_ruleset==1&&s.remove_gloves);
    assert(change(&s,SETTING_REMOVE_GLOVES,PAD_A)==MENU_REMOVE_GLOVES_CHANGED);
    assert(s.fight_ruleset==1&&!s.remove_gloves);
    assert(change(&s,SETTING_FIGHT_RULESET,PAD_LEFT)==MENU_FIGHT_RULESET_CHANGED);
    assert(s.fight_ruleset==0&&!s.remove_gloves);
    change(&s,SETTING_REMOVE_GLOVES,PAD_RIGHT);assert(s.remove_gloves&&s.fight_ruleset==0);
    s.fight_ruleset=2;change(&s,SETTING_FIGHT_RULESET,PAD_RIGHT);assert(s.remove_gloves&&s.fight_ruleset==3);
    s.fight_ruleset=1;change(&s,SETTING_FIGHT_RULESET,PAD_RIGHT);assert(!s.remove_gloves&&s.fight_ruleset==2);
    for(int layout=1;layout<LAYOUT_COUNT;++layout){
        s=(MenuState){.visible=1,.layout_style=layout};menu_return_setting(&s,SETTING_REMOVE_GLOVES);s.armed=1;
        assert(menu_button(&s,PAD_A,1)==MENU_REMOVE_GLOVES_CHANGED);assert(s.remove_gloves);
        assert(menu_is_top_edge_layout(&s)?s.topbar_tab==TOPBAR_SETTINGS&&s.settings_subtab==2:s.page==PAGE_GAME_SETTINGS);
    }
    puts("PASS: independent glove switch, Bare-Knuckle preset entry/exit, manual override and navigation in all layouts.");return 0;
}
