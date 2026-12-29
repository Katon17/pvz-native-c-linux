#include <cassert>
#include <cstdio>
#include "DynamicWeatherState.h"
int main(){
 WeatherStormState w; int thunder=0,full=0,visible=0; bool started=false;
 for(int i=0;i<610;i++) {bool t=w.Tick(true,false,true); if(t){thunder++;assert(w.flashTicks>=298);} if(w.flashTicks){started=true;float f=w.Flash();if(f>.99f)full++;if(f>.01f)visible++;} else if(started)break;}
 assert(thunder==1 && visible>=295 && full>=235);
 w.Reset(); for(int i=0;i<300;i++)w.Tick(true,false,false); assert(w.flashTicks==18); for(int i=0;i<18;i++)w.Tick(true,false,false);assert(w.flashTicks==0);
 w.Reset(); for(int i=0;i<300;i++)w.Tick(true,false,true);int saved=w.flashTicks;assert(!w.Tick(true,true,true) && w.flashTicks==saved);
 DynamicWeatherState s;s.Reset(9,false);s.phase=s.BLACKOUT_STORM;int bright=0,sounds=0;for(int i=0;i<2000;i++){if(s.Tick(false,false,false))sounds++;if(s.lightning.Flash()>.99f)bright++;}assert(sounds>=1 && bright>=235);
 printf("PASS extended visibility %d ticks, full brightness %d ticks, thunder at onset, ordinary storm unchanged and pause works\n",visible,full);
}
