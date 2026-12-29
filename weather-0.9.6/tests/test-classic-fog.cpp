#include <cassert>
#include <cstdio>
#include "DynamicWeatherState.h"
#include "DynamicFogGrid.h"
int main(){
 DynamicWeatherState w; w.Reset(19277,false); int phases[5]={}, fogs[5]={};
 // Lock state: random transitions never turn on extra fog.
 for(int i=0;i<400000;i++){w.Tick(false,false,false); assert(!w.fogWanted && w.fog==0);}
 // Unlocked, pick random eligible phase every minute; daytime excludes fog.
 w.Reset(8823,false);
 for(int i=0;i<120;i++){
   auto prior=w.phase; for(int j=0;j<6000;j++)w.Tick(false,false,true);
   assert(w.phase!=prior); phases[w.phase]++;if(w.fogWanted)fogs[w.phase]++;
   assert(w.phase!=w.DAY || !w.fogWanted);
 }
 assert(fogs[w.DAY]==0); for(int i=1;i<5;i++)assert(phases[i]>5 && fogs[i]>0);
 // Fog loses target during transition to clear day and vanishes smoothly.
 w.phase=w.DAY;w.fogWanted=true;w.fog=1;w.Tick(false,false,true);assert(!w.fogWanted && w.fog<1 && w.fog>0);
 for(int i=0;i<800;i++)w.Tick(false,false,true);assert(w.fog==0 && w.clear>.99f);
 auto tick=w.phaseTicks;float night=w.night;for(int i=0;i<1000;i++)w.Tick(true,false,true);assert(w.phaseTicks==tick && w.night==night);
 DynamicFogGrid f;f.Reset();for(int i=0;i<100;i++) f.Tick(true);assert(f.alpha[4][2]==200 && f.alpha[6][2]==255);
 // Plantern clears original-style radius. Removing it lets fog return.
 for(int i=0;i<100;i++){f.Tick(true);f.Reveal(6,2,4,0);}assert(f.alpha[6][2]==0 && f.alpha[4][2]==0 && f.alpha[4][6]>0);
 for(int i=0;i<100;i++)f.Tick(true);assert(f.alpha[6][2]==255);
 f.Reset();for(int i=0;i<100;i++)f.Tick(true);for(int i=0;i<100;i++){f.Tick(true);f.Reveal(6,2,1,0);}assert(f.alpha[6][2]==0 && f.alpha[4][2]>0);
 f.Reset();for(int i=0;i<60;i++)f.Tick(true,4000);assert(f.blow>.99f);f.Reset();assert(f.blow==0 && f.alpha[6][2]==0);
 printf("PASS lock, random weather, fog only eligible, gradual clear-day transition, pause, Plantern/Torchwood reveal & recovery, Blover: night=%d cloud=%d rain=%d storm=%d fog=%d/%d/%d/%d\n",phases[1],phases[2],phases[3],phases[4],fogs[1],fogs[2],fogs[3],fogs[4]);
}
