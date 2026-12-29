#include <cassert>
#include <cmath>
#include <cstdio>
#include "DynamicWeatherState.h"
int main(){
 using S=DynamicWeatherState;S s;s.Reset(713,false);
 for(int prev=0;prev<S::PHASE_COUNT;prev++){
  int n[9]={};int count=300000;
  for(int j=0;j<count;j++){auto p=s.ChooseNext(S::Phase(prev));assert(int(p)!=prev);++n[p];}
  if(prev!=S::BLACKOUT_STORM) assert(std::abs(double(n[S::BLACKOUT_STORM])/count-.05)<.0015);
  else assert(!n[S::BLACKOUT_STORM]);
  for(int d=0;d<4;d++) if(d!=prev) for(int nite=4;nite<8;nite++) if(nite!=prev) assert(n[d]>2.7*n[nite] && n[d]<3.3*n[nite]);
  printf("previous=%d: day total %.2f%% night total %.2f%% blackout %.2f%%\n",prev,100.*(n[0]+n[1]+n[2]+n[3])/count,100.*(n[4]+n[5]+n[6]+n[7])/count,100.*n[8]/count);
 }
 s.Reset(1,false);for(int j=0;j<2999;j++)s.Tick(false,false,true);assert(s.phase==S::DAY && s.phaseTicks==2999);s.Tick(false,false,true);assert(s.phase!=S::DAY && s.phaseTicks==0);
 s.Reset(5,false);s.phase=S::DAY_RAIN;for(int j=0;j<1000;j++)s.Tick(false,false,true);assert(s.night<.01f && s.rain>.99f && s.storm<.01f);
 s.Reset(5,false);s.phase=S::NIGHT_CLOUDY;for(int j=0;j<1000;j++)s.Tick(false,false,true);assert(s.night>.99f && s.cloud>.99f);
 s.Reset(5,false);s.phase=S::DAY_STORM;for(int j=0;j<1000;j++)s.Tick(false,false,true);assert(s.night<.01f && s.rain>.99f && s.storm>.99f);
 s.Reset(5,false);s.phase=S::BLACKOUT_STORM;int th=0,flash=0;for(int j=0;j<2000;j++){th+=s.Tick(false,false,true);if(s.lightning.Flash()>.99f)flash++;}assert(s.night>.99f && s.rain>.99f && s.blackout>.99f && th>0 && flash>=235);
 s.Reset(7,false);for(int i=0;i<1000;i++){s.phaseTicks=2999;s.Tick(false,false,false);assert(!s.fogWanted && s.fog==0);}
 int eligible=0,fog=0;for(int i=0;i<300000;i++){auto prev=s.phase;s.phaseTicks=2999;s.Tick(false,false,true);if(prev==S::DAY||s.phase==S::DAY)assert(!s.fogWanted);else{eligible++;fog+=s.fogWanted;}}assert(std::abs(double(fog)/eligible-.1)<.002);
 s.Reset(9,false);auto old=s.phase;for(int i=0;i<4000;i++)s.Tick(true,false,true);assert(s.phaseTicks==0&&s.phase==old);
 printf("PASS: 30 seconds, phase weighting, weather targets, blackout timing, fog 10%% and pause\n");
}
