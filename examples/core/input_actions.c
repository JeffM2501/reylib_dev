// input_actions.c : The game asks for actions, and the player chooses the keys for them

#include "examples.h"

typedef enum Action { ACTION_LEFT = 0, ACTION_RIGHT, ACTION_JUMP, ACTION_MAX } Action;

static const char* Names[ACTION_MAX] = { "Left", "Right", "Jump" };
static RLKeyboardPhysicalKey Keys[ACTION_MAX] = { RLPK_A, RLPK_D, RLPK_SPACE };
static const RLGamepadButton Buttons[ACTION_MAX] = { RLGB_DPAD_LEFT, RLGB_DPAD_RIGHT, RLGB_SOUTH };

static bool IsActionDown(Action action)
{
    return rlIsPhysicalKeyDown(Keys[action]) || rlIsGamepadButtonDown(0, Buttons[action]);
}

static bool IsActionPressed(Action action)
{
    return rlIsPhysicalKeyPressed(Keys[action]) || rlIsGamepadButtonPressed(0, Buttons[action]);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input actions", RLWF_RESIZABLE))
        return 1;

    rlInitGamepads();
    RLPoint2F player = (RLPoint2F){ 480, 400 };
    float fall = 0;
    int waiting = -1;       // The action that gets the next key

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (waiting >= 0)
        {
            for (uint32_t i = 0; i < rlGetKeyDownEventListSize() && waiting >= 0; i++)
            {
                bool isDown = false;
                RLKeyboardPhysicalKey key = rlGetKeyDownEventListItem(i, &isDown);
                if (isDown)
                {
                    Keys[waiting] = key;
                    waiting = -1;
                }
            }
        }
        else
        {
            player.X += (IsActionDown(ACTION_RIGHT) - IsActionDown(ACTION_LEFT)) * 300 * rlGetFrameTime();
            if (IsActionPressed(ACTION_JUMP) && player.Y >= 400)
                fall = -600;
        }
        fall += 1500 * rlGetFrameTime();
        player.Y = fminf(player.Y + fall * rlGetFrameTime(), 400);

        rlClearBackground(RAYWHITE);
        rlDrawRectangle((RLRectangle2F){ 0, 440, 960, 100 }, LIGHTGRAY);
        rlDrawRectangleRounded((RLRectangle2F){ player.X - 20, player.Y - 40, 40, 80 }, 8, BLUE);

        rlDrawText(NULL, "Click an action, then press the new key for it", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        for (int i = 0; i < ACTION_MAX; i++)
        {
            const char* key = waiting == i ? "press a key" : rlGetKeyName(rlGetLogicalKey(Keys[i]));
            if (exButton((RLRectangle2F){ 20, 60.0f + i * 40, 200, 30 }, exText("%s: %s", Names[i], key)))
                waiting = i;
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
