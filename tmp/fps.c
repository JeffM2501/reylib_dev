#include "SDL3/SDL.h"
#include <stdio.h>
#include "reylib.h"
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return (x>y)-(x<y);}
static void show(const char*n,double*t,int c){double s=0;for(int i=0;i<c;i++)s+=t[i];qsort(t,c,8,cmp);printf("MEASURE %-28s total %.1f ms, median %.2f, 90%% %.2f, max %.2f\n",n,s,t[c/2],t[c*9/10],t[c-1]);}
int main(void){ rlInitAppSimple(320,200,"x",RLWF_HIDDEN|RLWF_NO_VSYNC); double t[300];
 printf("MEASURE vsync off: %d\n",(rlGetWindowFlags()&RLWF_NO_VSYNC)!=0);
 for(int k=0;k<5;k++){ int fps[5]={0,100,100,60,30}; rlSetTargetFPS(fps[k]); for(int i=0;i<5;i++)rlEndFrame();
  for(int i=0;i<100;i++){double a=rlGetTime(); if(k!=2)rlClearBackground(RED); rlEndFrame(); t[i]=(rlGetTime()-a)*1000;} char n[40]; SDL_snprintf(n,40,"%d frames per second%s",fps[k],k==2?" empty":""); show(n,t,100);}
 for(int i=0;i<100;i++){double a=rlGetTime(); rlWaitTime(0.008); t[i]=(rlGetTime()-a)*1000;} show("rlWaitTime 8 ms",t,100);
 rlShutdown(); return 0;}
