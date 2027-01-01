// sprite_animation.c : A walking robot, at any speed

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - sprite animation", RLWF_RESIZABLE))
        return 1;

    RLTexture sheet = exMakeTexture(exMakeRobotSheet());
    sheet.Filter = RLTF_NEAREST;
    float speed = 8, frame = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        frame = fmodf(frame + speed * rlGetFrameTime(), 6);

        rlClearBackground(RAYWHITE);
        rlDrawTexture(sheet, (RLRectangle2F){ 40, 100, 576, 96 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 40, 100, 576, 96 }, 1, LIME);
        rlDrawRectangleOutline((RLRectangle2F){ 40 + (int)frame * 96.0f, 100, 96, 96 }, 3, RED);
        rlDrawTextureRect(sheet, (RLRectangle2F){ (int)frame * 32.0f, 0, 32, 32 }, (RLRectangle2F){ 340, 250, 256, 256 }, WHITE);
        speed = exSlider((RLRectangle2F){ 40, 40, 300, 30 }, "Pictures in a second", speed, 1, 30);

        rlEndFrame();
    }

    rlDestroyTexture(sheet);
    rlShutdown();
    return 0;
}
