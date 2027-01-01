// delta_time.c : Movement that is the same at every frame rate

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - delta time", RLWF_RESIZABLE))
        return 1;

    RLPoint2F steady = (RLPoint2F){ 0, 180 }, perFrame = (RLPoint2F){ 0, 340 };
    int limit = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // The wheel changes how many frames there are
        limit = (int)rlClamp(limit + rlGetMouseWheelMove().Y * 5, 0, 240);
        rlSetTargetFPS((uint32_t)limit);
        if (rlIsPhysicalKeyPressed(RLPK_R))
            steady.X = perFrame.X = 0;

        steady.X = fmodf(steady.X + 240 * rlGetFrameTime(), 960);   // 240 pixels in a second
        perFrame.X = fmodf(perFrame.X + 4, 960);                    // 4 pixels in a frame, whatever that takes

        rlClearBackground(RAYWHITE);
        rlDrawCircle(steady, 30, BLUE);
        rlDrawText(NULL, "x += 240 * rlGetFrameTime()", (RLPoint2F){ 20, 120 }, 20, BLUE);
        rlDrawCircle(perFrame, 30, RED);
        rlDrawText(NULL, "x += 4", (RLPoint2F){ 20, 280 }, 20, RED);
        rlDrawText(NULL, limit == 0 ? "No limit besides the screen" : exText("At most %d frames per second", limit), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "Turn the wheel to change the limit, press R to start again", (RLPoint2F){ 20, 50 }, 10, GRAY);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
