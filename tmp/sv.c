#include "SDL3/SDL.h"
#include <stdio.h>
#include "reylib.h"
#define main shaders_main
#define rlInitAppSimple(a,b,c,d) rlInitAppSimple(a,b,c,(d)|RLWF_HIDDEN|RLWF_NO_VSYNC)
#define rlGetTime() (1.9+Frames*0.0)
static int Frames; static const char* Out;
#define rlWantExit() (Frames++ >= 5)
#define rlEndFrame() do{ if(Frames==5){RLImage i=rlTakeScreenshot();puts(rlSaveImage(i,Out)?Out:"not saved");rlDestroyImage(i);} rlEndFrame(); }while(0)
#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#include "reylib_io_image_save.h"
#include "shaders.c"
#undef main
int main(int c,char**v){Out=v[1];return shaders_main();}
