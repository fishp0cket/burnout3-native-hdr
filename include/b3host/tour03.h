#pragma once
#include <cstdint>

// The simulation owns this snapshot. Renderer changes take effect on entering a stage.
// A replay without the tour03 entry and every non-Tour mode use zero.
namespace b3tour {
using Word = std::uint64_t;
inline Word active = 0;
enum Shift : unsigned { Hold=0, Recover=1, Steering=2, Impact=5, Blast=8, Catch=11,
                        Aggression=14, Pace=17, Grid=20, Seconds=23, Gravity=34,
                        Import=40, Radius=41, Laps=44 };
inline unsigned get(unsigned shift, unsigned mask=7) { return unsigned(active>>shift)&mask; }
inline bool flag(unsigned shift) { return get(shift,1)!=0; }
inline float rate(unsigned shift) {
    constexpr float rates[]={1.f,0.f,.5f,.75f,1.25f,1.5f,2.f,1.f};
    return rates[get(shift)];
}
inline float pace(float speed) {
    constexpr float ratio[]={1.f,.9f,.95f,1.05f,1.10f,1.f,1.f,1.f};
    return speed>0 ? speed*ratio[get(Pace)] : speed;
}
inline float catchup(float base,float target) {
    if(!get(Catch)) return target;
    return base+(target-base)*rate(Catch);
}
inline int rivals(int stock) {
    int cap=int(get(Grid));
    return cap>=1 && cap<=5 && stock>cap && stock<=5 ? cap : stock;
}
inline bool player_blast=false;
inline float radius=1.f;
inline bool race=false;
inline void (*sync_stage)()=nullptr;
}
