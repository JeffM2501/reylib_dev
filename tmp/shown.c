#include "SDL3/SDL.h"
#include <stdio.h>
#include "reylib.h"
static void frames(int n,int*m,int*r){*m=*r=0;for(int i=0;i<n;i++){rlBeginFrame();rlClearBackground(RED);rlEndFrame();*m+=rlWasWindowMoved();*r+=rlWasWindowResized();SDL_Delay(5);}}
int main(void){ if(!rlInitAppSimple(320,200,"x",RLWF_RESIZABLE)){printf("SHOWN no window\n");return 1;}
 int m,r; printf("SHOWN video %s\n",SDL_GetCurrentVideoDriver()); frames(30,&m,&r);
 rlSetWindowPosition((RLPoint2F){150,120}); RLPoint2F p=rlGetWindowPosition(); frames(30,&m,&r); printf("SHOWN move: at %g,%g moved=%d\n",p.X,p.Y,m);
 rlSetWindowSize((RLVector2F){400,300}); RLVector2F s=rlGetWindowSize(); frames(30,&m,&r); printf("SHOWN size: %g,%g resized=%d\n",s.X,s.Y,r);
 RLImage i=rlNewImage(4,4,false,RED); rlSetWindowIcon(i); rlDestroyImage(i); rlShutdown(); printf("SHOWN end\n"); return 0;}
