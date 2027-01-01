// undo_redo.c : Goes back to earlier moves, and forward again

#include "examples.h"

#define MAX_STEPS 32

typedef struct State
{
    int X, Y;
    RLColor Color;
}State;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - undo redo", RLWF_RESIZABLE))
        return 1;

    // The oldest step is replaced when there is no more room
    State steps[MAX_STEPS] = { { 5, 4, { 190, 33, 55, 255 } } };
    int first = 0, current = 0, last = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        State state = steps[current % MAX_STEPS];
        bool isControl = rlIsPhysicalKeyDown(RLPK_LCTRL) || rlIsPhysicalKeyDown(RLPK_RCTRL);

        // Logical keys follow the letters on the keyboard
        if (isControl && rlIsLogicalKeyPressed(RLVK_Z) && current > first)
            current--;
        else if (isControl && rlIsLogicalKeyPressed(RLVK_Y) && current < last)
            current++;
        else
        {
            state.X = (int)rlClamp((float)state.X + rlIsPhysicalKeyPressed(RLPK_RIGHT) - rlIsPhysicalKeyPressed(RLPK_LEFT), 0, 15);
            state.Y = (int)rlClamp((float)state.Y + rlIsPhysicalKeyPressed(RLPK_DOWN) - rlIsPhysicalKeyPressed(RLPK_UP), 0, 7);
            if (rlIsPhysicalKeyPressed(RLPK_SPACE))
                state.Color = rlColorFromHSV((float)exRandom(0, 360), 0.7f, 0.8f);

            if (memcmp(&state, &steps[current % MAX_STEPS], sizeof(state)) != 0)
            {
                // A new step, which also forgets what was undone
                last = ++current;
                steps[current % MAX_STEPS] = state;
                if (last - first >= MAX_STEPS)
                    first = last - MAX_STEPS + 1;
            }
        }
        state = steps[current % MAX_STEPS];

        rlClearBackground(RAYWHITE);
        for (int i = 0; i <= 16; i++)
            rlDrawLine((RLPoint2F){ 160 + i * 40.0f, 130 }, (RLPoint2F){ 160 + i * 40.0f, 450 }, 1, LIGHTGRAY);
        for (int i = 0; i <= 8; i++)
            rlDrawLine((RLPoint2F){ 160, 130 + i * 40.0f }, (RLPoint2F){ 800, 130 + i * 40.0f }, 1, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ 160 + state.X * 40.0f, 130 + state.Y * 40.0f, 40, 40 }, state.Color);

        for (int i = first; i <= last; i++)
            rlDrawRectangle((RLRectangle2F){ 160 + (i - first) * 20.0f, 480, 16, 16 }, i == current ? RED : i < current ? GRAY : LIGHTGRAY);
        rlDrawText(NULL, "Arrow keys: move, Space: new color", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "Control and Z: undo, Control and Y: redo", (RLPoint2F){ 20, 50 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
