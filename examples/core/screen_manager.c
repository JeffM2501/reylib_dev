// screen_manager.c : A game with a title, a level and an ending

#include "examples.h"

typedef enum Screen { SCREEN_LOGO = 0, SCREEN_TITLE, SCREEN_GAME, SCREEN_ENDING } Screen;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - screen manager", RLWF_RESIZABLE))
        return 1;

    Screen screen = SCREEN_LOGO, next = SCREEN_LOGO;
    float time = 0, fade = 1;
    int score = 0;
    RLPoint2F target = (RLPoint2F){ 480, 270 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        time += rlGetFrameTime();
        bool isConfirmed = rlIsPhysicalKeyPressed(RLPK_RETURN) || rlIsMouseButtonPressed(RLMB_LEFT);

        if (next != screen)
        {
            // First the old screen becomes dark, then the new one appears
            fade += rlGetFrameTime() * 3;
            if (fade >= 1)
            {
                fade = 1;
                screen = next;
                time = 0;
                score = screen == SCREEN_GAME ? 0 : score;
            }
        }
        else
        {
            fade = fmaxf(fade - rlGetFrameTime() * 3, 0);
            switch (screen)
            {
                case SCREEN_LOGO: if (time > 2) next = SCREEN_TITLE; break;
                case SCREEN_TITLE: if (isConfirmed) next = SCREEN_GAME; break;
                case SCREEN_GAME:
                    if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointCircle(rlGetMousePosition(), target, 30))
                    {
                        score++;
                        target = (RLPoint2F){ (float)exRandom(50, 900), (float)exRandom(100, 490) };
                    }
                    if (time > 15)
                        next = SCREEN_ENDING;
                    break;
                default: if (isConfirmed) next = SCREEN_TITLE; break;
            }
        }

        switch (screen)
        {
            case SCREEN_LOGO:
                rlClearBackground(RAYWHITE);
                exDrawTextCentered("A studio presents", 480, 250, 30, GRAY);
                break;
            case SCREEN_TITLE:
                rlClearBackground(LIME);
                exDrawTextCentered("CIRCLE CLICKER", 480, 180, 60, DARKGREEN);
                exDrawTextCentered("Press Enter or click to play", 480, 300, 20, DARKGREEN);
                break;
            case SCREEN_GAME:
                rlClearBackground(SKYBLUE);
                rlDrawCircle(target, 30, RED);
                rlDrawText(NULL, exText("Score: %d   Time: %.0f", score, ceilf(fmaxf(15 - time, 0))), (RLPoint2F){ 20, 20 }, 30, DARKBLUE);
                break;
            default:
                rlClearBackground(GOLD);
                exDrawTextCentered(exText("You got %d!", score), 480, 200, 60, BROWN);
                exDrawTextCentered("Press Enter or click to go back to the title", 480, 300, 20, BROWN);
                break;
        }
        rlDrawRectangle((RLRectangle2F){ 0, 0, rlGetWindowSize().X, rlGetWindowSize().Y }, rlColorAlpha(BLACK, fade));

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
