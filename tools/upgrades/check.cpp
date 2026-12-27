#include "b3settings/page.h"
#include "game_options.h"
#include "party_modes.h"
#include "game_mods.h"
#include <cassert>
#include <bit>
#include <iostream>
using namespace b3settings;
using namespace b3native;
void b3host::fatal(const std::string& m){throw std::runtime_error(m);}
int main(){
 Settings s; Env env;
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
 assert(hud==12 && native==22);
 assert(c.tabs.back().rows[1].label=="TEST");
 for (int cat=1;cat<=6;++cat){
    auto pick=s; pick.wtup_category=cat;
    auto filtered=build_content(pick,env);
    const auto& rows=filtered.tabs[index].rows;
    assert(rows.size()>=3 && rows.front().label=="CATEGORY" && rows[1].kind==RowKind::kSection);
    if(cat==6) assert(rows.size()==14);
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
 std::cout<<"PASS: 15600 packed states, 6 category filters, gravity and laps"<<std::endl;
 std::cout<<"PASS: 22 native controls, 12 HUD rows, input, INI, stages, simulated hooks and 264 combinations\n";
}
