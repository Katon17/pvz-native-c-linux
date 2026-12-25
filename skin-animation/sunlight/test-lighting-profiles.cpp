#include "Lawn/LightingProfiles.h"
#include <cassert>
#include <cstdio>
int main(){
 auto d=GetLightingProfile(BACKGROUND_1_DAY), n=GetLightingProfile(BACKGROUND_2_NIGHT), p=GetLightingProfile(BACKGROUND_3_POOL), f=GetLightingProfile(BACKGROUND_4_FOG), r=GetLightingProfile(BACKGROUND_5_ROOF), b=GetLightingProfile(BACKGROUND_6_BOSS);
 assert(d.theme==0 && d.backdropShade==40 && d.shadowOpacity==0.25f);
 assert(n.theme==1 && n.backdropShade==0 && n.shadowOpacity>0); assert(p.theme==0 && p.backdropShade==28); assert(f.theme==2 && f.backdropShade==0); assert(r.theme==0 && r.backdropShade==35); assert(b.theme==3 && b.shadowOpacity>0);
 auto g=GetLightingProfile(BACKGROUND_GREENHOUSE), m=GetLightingProfile(BACKGROUND_MUSHROOM_GARDEN), a=GetLightingProfile(BACKGROUND_ZOMBIQUARIUM), t=GetLightingProfile(BACKGROUND_TREEOFWISDOM);
 assert(g.theme==4 && g.shadowOpacity==0 && m.theme==5 && m.shadowOpacity==0 && a.theme==6 && a.shadowOpacity==0 && t.theme==7 && t.shadowOpacity==0);
 assert(GetLightingProfile(static_cast<BackgroundType>(999)).theme==-1);
 puts("PASS all ten backdrop profiles; daylight unchanged; special scenes skip projected shadows");
}
