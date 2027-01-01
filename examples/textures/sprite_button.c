// sprite_button.c : A button with three looks and a sound

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - sprite button", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();
    RLSound click = exMakeBeep(880, 0.15f);

    // Normal, under the mouse and pressed, one below the other
    const RLColor colors[3] = { BLUE, SKYBLUE, DARKBLUE };
    RLImage image = rlNewImage(240, 240, true, BLANK);
    rlBeginImage(image);
    for (int i = 0; i < 3; i++)
    {
        float y = i * 80.0f, down = i == 2 ? 6.0f : 0.0f;
        rlDrawRectangleRounded((RLRectangle2F){ 0, y + 6, 240, 74 }, 20, rlColorBrightness(DARKBLUE, -0.4f));
        rlDrawRectangleRounded((RLRectangle2F){ 0, y + down, 240, 72 }, 20, colors[i]);
        exDrawTextCentered("START", 120, y + 22 + down, 30, WHITE);
    }
    rlEndImage();
    RLTexture button = exMakeTexture(image);
    int clicks = 0;
    bool isHeld = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLRectangle2F place = { 360, 230, 240, 80 };
        bool isHovered = rlCheckCollisionPointRectangle(rlGetMousePosition(), place);
        if (isHovered && rlIsMouseButtonPressed(RLMB_LEFT))
            isHeld = true;
        if (rlIsMouseButtonReleased(RLMB_LEFT))
        {
            // Only counts if the mouse is still on it
            if (isHeld && isHovered)
            {
                clicks++;
                rlPlaySound(click);
            }
            isHeld = false;
        }

        int look = isHeld && isHovered ? 2 : isHovered ? 1 : 0;
        rlClearBackground(RAYWHITE);
        rlDrawTextureRect(button, (RLRectangle2F){ 0, look * 80.0f, 240, 80 }, place, WHITE);
        exDrawTextCentered(exText("Clicked %d times", clicks), 480, 350, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(button);
    rlDestroySound(click);
    rlShutdown();
    return 0;
}
