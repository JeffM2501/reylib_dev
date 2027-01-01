// input_gamepad.c : Shows everything that a gamepad does

#include "examples.h"

static void DrawStick(RLPoint2F center, RLVector2F stick, bool isPressed)
{
    rlDrawCircle(center, 50, LIGHTGRAY);
    rlDrawCircle(rlVector2FAdd(center, rlVector2FScale(stick, 30)), 30, isPressed ? RED : DARKGRAY);
}

static void DrawButton(RLPoint2F center, RLGamepadButton button)
{
    bool isDown = rlIsGamepadButtonDown(0, button);
    rlDrawCircle(center, 20, isDown ? RED : LIGHTGRAY);
    exDrawTextCentered(rlGetGamepadButtonName(0, button), center.X, center.Y - 5, 10, isDown ? WHITE : DARKGRAY);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input gamepad", RLWF_RESIZABLE))
        return 1;

    rlInitGamepads();
    RLGamepadButton last = RLGB_NONE;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (!rlIsGamepadAvailable(0))
        {
            exDrawTextCentered("Connect a gamepad", 480, 260, 20, GRAY);
        }
        else
        {
            rlDrawText(NULL, rlGetGamepadName(0), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
            DrawStick((RLPoint2F){ 300, 300 }, rlGetGamepadStick(0, RLGS_LEFT), rlIsGamepadButtonDown(0, RLGB_LEFT_STICK));
            DrawStick((RLPoint2F){ 560, 380 }, rlGetGamepadStick(0, RLGS_RIGHT), rlIsGamepadButtonDown(0, RLGB_RIGHT_STICK));

            DrawButton((RLPoint2F){ 680, 340 }, RLGB_SOUTH);
            DrawButton((RLPoint2F){ 720, 300 }, RLGB_EAST);
            DrawButton((RLPoint2F){ 640, 300 }, RLGB_WEST);
            DrawButton((RLPoint2F){ 680, 260 }, RLGB_NORTH);
            DrawButton((RLPoint2F){ 440, 270 }, RLGB_BACK);
            DrawButton((RLPoint2F){ 520, 270 }, RLGB_START);
            DrawButton((RLPoint2F){ 300, 170 }, RLGB_LEFT_SHOULDER);
            DrawButton((RLPoint2F){ 680, 170 }, RLGB_RIGHT_SHOULDER);

            float left = rlGetGamepadAxis(0, RLGA_LEFT_TRIGGER), right = rlGetGamepadAxis(0, RLGA_RIGHT_TRIGGER);
            rlDrawRectangle((RLRectangle2F){ 270, 100, 60, 30 }, LIGHTGRAY);
            rlDrawRectangle((RLRectangle2F){ 270, 100, 60 * left, 30 }, RED);
            rlDrawRectangle((RLRectangle2F){ 650, 100, 60, 30 }, LIGHTGRAY);
            rlDrawRectangle((RLRectangle2F){ 650, 100, 60 * right, 30 }, RED);

            // The triggers also shake it
            if (left > 0.1f || right > 0.1f)
                rlSetGamepadVibration(0, left, right, 0.1f);

            RLGamepadButton pressed = rlGetGamepadButtonPressed(0);
            if (pressed != RLGB_NONE)
                last = pressed;
            if (last != RLGB_NONE)
                rlDrawText(NULL, exText("Last button: %s", rlGetGamepadButtonName(0, last)), (RLPoint2F){ 20, 500 }, 20, GRAY);
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
