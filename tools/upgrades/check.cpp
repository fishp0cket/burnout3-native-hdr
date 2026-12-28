#include "b3settings/page.h"
#include "game_options.h"
#include "party_modes.h"
#include "game_mods.h"
#include <cassert>
#include "tour_pnach.h"
#include <sstream>
#include <bit>
#include <iostream>
using namespace b3settings;
using namespace b3native;
void b3host::fatal(const std::string& m){throw std::runtime_error(m);}
int main(){
 Settings s; Env env;
 {
   Settings test;
   assert(!test.ambient_occlusion && test.ao_world==0 && test.ao_moving==5);
   auto content=build_content(test,env);
   int count=0;
   for(const auto& tab:content.tabs) for(const auto& row:tab.rows){
     bool ao=row.id==373 || (row.id>=0x15300 && row.id<0x15300+13);
     if(!ao)continue;
     assert(tab.label=="AO");
     assert(apply_edit(test,{row.id,999}));
     ++count;
   }
   assert(count==14 && test.ambient_occlusion);
   assert(test.ao_moving==25 && test.ao_world==25 && test.ao_radius==5 && test.ao_world_radius==5);
   assert(test.ao_samples==4 && test.ao_range==2 && test.ao_view==8);
   assert(test.ao_body==5 && test.ao_tyre==5 && test.ao_softness==3);
   assert(from_ini(to_ini(test))==test);
   auto old=from_ini("version=5\nao_moving=3\nao_view=1\nao_radius=1\n");
   assert(old.ao_moving==3 && old.ao_view==1 && old.ao_radius==1);
 }
 auto add=[&](unsigned id,std::string label,bool sec){
   Row r;r.id=id;r.label=label;r.kind=sec?RowKind::kSection:RowKind::kToggle;
   if(!sec)r.values={"Off","On"};
   env.mod_rows.push_back(r);
 };
 add(kSectionModBase,"B3WT-HUD",true);
 for(unsigned j=0;j<12;++j)add(kModRowBase+j,"HUD "+std::to_string(j),false);
 add(kSectionModBase+12,"OTHER",true);add(kModRowBase+12,"TEST",false);
 auto c=build_content(s,env);
 assert(duplicate_ids(c).empty());
 size_t index=0;while(index<c.tabs.size() && c.tabs[index].label!="UPGRADES")++index;
 assert(index<c.tabs.size() && c.tabs.back().label=="MODS");
 Menu m;m.open(index);m.update(c,{}); Input down;down.down=true;m.update(c,down);m.update(c,{});
 Input in;in.right=true;auto edits=m.update(c,in).edits;
 assert(edits.size()==1 && apply_edit(s,edits[0]) && s.wtup_enable==1);
 assert(tour_upgrades(s)!=0 && !tour_changes(tour_upgrades(s),true));
 s.wtup_breaker=2;
 c=build_content(s,env);
 assert(duplicate_ids(c).empty());
 int hud=0,native=0;
 for(auto& r:c.tabs[index].rows){
   if(r.kind==RowKind::kSection)continue;
   if(r.id>=kModRowBase && r.id<kModRowEnd){assert(r.label.starts_with("HUD "));++hud;continue;}
   ++native;
   Settings copy=s;
   assert(apply_edit(copy,{r.id,1}));
   assert(from_ini(to_ini(copy))==copy);
   std::cout<<r.label<<"\n";
 }
 assert(hud==12 && native==37);
 assert(c.tabs.back().rows[1].label=="TEST");
 for (int cat=1;cat<=9;++cat){
    auto pick=s; pick.wtup_category=cat;
    auto filtered=build_content(pick,env);
    const auto& rows=filtered.tabs[index].rows;
    assert(rows.size()>=3 && rows.front().label=="CATEGORY" && rows[1].kind==RowKind::kSection);
    if(cat==9) assert(rows.size()==14);
 }
 assert(duplicate_ids(build_content(s,Env{})).empty());
 for (int grav=0;grav<4;++grav) for(int lap=0;lap<=5;++lap)
 for(int reach=0;reach<5;++reach) for(int def=0;def<5;++def) for(int boost=0;boost<26;++boost) {
    Settings t; t.wtup_enable=1;t.wtup_gravity=grav;t.wtup_laps=lap;t.wtup_reach=reach;
    t.wtup_deform=def;t.wtup_infinite=boost==25;t.wtup_drain=boost%5;t.wtup_earn=(boost/5)%5;
    auto w=tour_upgrades(t);assert(w<0x80000000 && tour_enabled(w));
    assert(tour_infinite(w)==(boost==25) && tour_laps(w)==unsigned(lap));
    if(boost<25)assert(tour_rate(w,18)==0.5f+t.wtup_drain*0.25f && tour_rate(w,21)==0.5f+t.wtup_earn*0.25f);
    constexpr float scale[]={0.25f,0.5f,1.f,1.5f};
    assert(tour_gravity(w)==scale[grav] && tour_rate(w,27)==0.5f+reach*0.25f);
    assert(GameMods::deform_scale(tour_deform(w))==0.5f*def);
 }
 s.wtup_lift=7;s.wtup_hits=3;s.wtup_crash=1;s.wtup_deform=4;s.wtup_damage_off=1;s.wtup_timer=2;
 s.wtup_drain=0;s.wtup_earn=4;s.wtup_reach=3;
 assert(from_ini(to_ini(s))==s);
 static unsigned char ram[0x2000000];
 b3host::detail::g_windows={ram,sizeof ram};
 GameOptions p;
 p.set_query([]{return 0x1fffu;});p.set_tour_query([&]{return tour_upgrades(s);});
 auto stage=[&](unsigned cur,unsigned tag,int type,int mode){
   b3host::store(kGoCurrentMode,cur);b3host::store(cur+0x1b8,tag);
   b3host::store(kGoMenuChoices+4,type);b3host::store(kGoMenuChoices+8,mode);p.refresh();
 };
 constexpr unsigned tag=0x51B928;
 stage(kGoOnePlayerStage,tag,0,2);
 assert(p.lift()==1.75f && p.latched()==0x138e && p.record_bits()!=0);
 s.wtup_enable=0;p.refresh();assert(p.latched()==0x138e);
 stage(kGoOnePlayerStage,kGoSingleEventTag,1,0);assert(p.latched()==0x1fff);
 stage(kGoOnePlayerStage,tag,0,0);assert(!p.latched());
 s.wtup_enable=1;
 stage(kGoOnePlayerStage,tag,0,3);assert(!p.latched());
 stage(kGoTwoPlayerStage,tag,0,0);assert(!p.latched());
 stage(kGoOnePlayerStage,tag,0,2);
 assert(tour_deform(tour_upgrades(s))==4);
 GameOptions::instance()=&p;
 b3host::CallArgs a{};b3host::CallResult r{};
 a.gpr[0].w[0]=0x64E53C;
 b3host::store<float>(0x64e57c,4.f);
 p.burn_=[](auto&,auto&){assert(b3host::load<float>(0x64e57c)==2.f);};
 GameOptions::burn(a,r);assert(b3host::load<float>(0x64e57c)==4.f);
 a.fpr[0]=std::bit_cast<unsigned>(2.f);
 p.earn_=[](const auto& arg,auto&){assert(std::bit_cast<float>(arg.fpr[0])==3.f);};
 GameOptions::earn(a,r);
 p.timer_=[](auto&,auto&){};GameOptions::timer(a,r);
 assert(b3host::load<float>(0x64E740)==90.f);
 a.gpr[0].w[0]=0x64e470;
 static int hits=0;p.health_=[](auto&,auto&){++hits;};
 GameOptions::health(a,r);assert(hits==0);a.gpr[0].w[0]+=0x27d0;GameOptions::health(a,r);assert(hits==1);
 for(int l=0;l<=10;++l)for(int b=0;b<3;++b)for(int h=0;h<4;++h)for(int x=0;x<2;++x){
    s.wtup_lift=l;s.wtup_breaker=b;s.wtup_hits=h;s.wtup_crash=x;
    unsigned w=tour_party(tour_upgrades(s));
    assert(!(w&~0x138eu) && !!(w&kPartyCrash)==bool(x) && !!party_moon(w)==bool(l));
    assert(!!(w&kGameOptCrashFull)==(b==2) && game_options_cars(w)==unsigned(b?h:0));
 }
 s.wtup_laps=5;s.wtup_infinite=1;s.wtup_gravity=1;
 stage(0,0,0,0);stage(kGoOnePlayerStage,tag,0,0);
 p.laps_=[](auto&,auto& out){out.v0.w[0]=3;};GameOptions::laps(a,r);assert(r.v0.w[0]==5);
 p.laps_=[](auto&,auto& out){out.v0.w[0]=1;};GameOptions::laps(a,r);assert(r.v0.w[0]==1);
 a.gpr[0].w[0]=0x64e53c;
 p.burn_=[](auto&,auto&){assert(b3host::load<unsigned char>(0x64e58c)==1);};
 GameOptions::burn(a,r);assert(!b3host::load<unsigned char>(0x64e58c));
 PartyModes q; PartyModes::instance()=&q;
 q.set_input(p.latched(),false,0,0,p.lift(),p.gravity());
 a.gpr[0].w[0]=0x600000;
 b3host::store<unsigned>(0x601580,0x64d3b0);b3host::store<float>(0x4c9cc4,-20);
 q.driving_forces_=[](auto&,auto&){assert(b3host::load<float>(0x4c9cc4)==-10);};
 PartyModes::driving_forces(a,r);assert(b3host::load<float>(0x4c9cc4)==-20);
 Settings custom;
 auto change=[&](std::string name,int value){
    auto menu=build_content(custom,env);
    for(auto& row:menu.tabs[index].rows) if(row.label==name) {
        assert(apply_edit(custom,{row.id,std::size_t(value)}));return;
    }
    assert(false);
 };
 change("WORLD TOUR MODS",1);change("CUSTOM SECONDS",427);change("RIVAL LIMIT",2);
 change("SAVE TO SLOT",1);change("SLOT",1);change("RIVAL LIMIT",4);change("SAVE TO SLOT",1);
 change("RESET GAMEPLAY",1);assert(!custom.wtup_enable);
 custom=from_ini(to_ini(custom));
 custom.hd_pack_dir=std::string(250,'d');custom.music_folder=std::string(250,'m');
 auto payload=hset_encode(custom,123);unsigned nbytes=0;
 assert(!payload.empty() && hset_serial(payload.data(),&nbytes)==123);
 assert(from_ini(std::string_view(reinterpret_cast<const char*>(payload.data()+16),nbytes))==custom);
 change("LOAD SLOT",1);assert(custom.wtup_grid==4);
 change("SLOT",0);change("LOAD SLOT",1);
 assert(custom.wtup_grid==2 && custom.wtup_seconds==427);
 custom.wtup_hold=1;custom.wtup_aggro=6;custom.wtup_pace=4;custom.wtup_catchup=1;custom.wtup_longlaps=3;
 p.advanced=[&] {return tour03(custom);};
 stage(0,0,0,0);stage(kGoOnePlayerStage,tag,0,0);
 assert(b3tour::race && b3tour::rivals(5)==2 && b3tour::rivals(1)==1);
 assert(b3tour::catchup(45,80)==45 && b3tour::pace(100)==110);
 assert(b3tour::rate(b3tour::Aggression)==2 && b3tour::flag(b3tour::Hold));
 p.laps_=[](auto&,auto& out){out.v0.w[0]=4;};GameOptions::laps(a,r);assert(r.v0.w[0]==8);
 stage(0,0,0,0);assert(!b3tour::active && !b3tour::race && b3tour::pace(100)==100);
 stage(kGoOnePlayerStage,tag,0,2);GameOptions::timer(a,r);assert(b3host::load<float>(0x64E740)==427);
 std::string ok="patch=1,EE,004C9CC4,word,C1200000\r\npatch=1,EE,0064E740,word,42F00000\n";
 std::istringstream valid(ok);
 b3tour::Word parsed=0;
 assert(b3tour::parse(valid,parsed));
 assert((parsed>>34)==10 && ((parsed>>23)&2047)==120);
 for(auto bad:{ok+ok,ok+"patch=1,EE,00100000,word,00000000",std::string("patch=1,EE,004C9CC4,word,FFC00000"),ok+"unknown"}) {
    std::istringstream inbad(bad);b3tour::Word dst=0;
    assert(!b3tour::parse(inbad,dst) && !dst);
 }
 std::cout<<"PASS: 15600 packed states, 9 category filters, presets, PNACH, AI and laps"<<std::endl;
 std::cout<<"PASS: 37 native controls, 12 HUD rows, input, INI, stages, simulated hooks and 264 combinations\n";
}
