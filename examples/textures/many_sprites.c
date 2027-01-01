// many_sprites.c : How many robots can jump around at the same time

#include "examples.h"

#define MAX_ROBOTS 200000

typedef struct Robot
{
    RLPoint2F Position;
    RLVector2F Speed;
    RLColor Color;
}Robot;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - many sprites", RLWF_RESIZABLE))
        return 1;

    Robot* robots = (Robot*)rlMemAlloc(MAX_ROBOTS * sizeof(Robot));
    int count = 0, wanted = 1000;
    RLTexture sheet = exMakeTexture(exMakeRobotSheet());

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_LEFT))
            wanted += (int)(rlGetFrameTime() * 20000) + 1;
        for (; robots && count < wanted && count < MAX_ROBOTS; count++)
        {
            robots[count].Position = count < 1000 ? (RLPoint2F){ 480, 270 } : rlGetMousePosition();
            robots[count].Speed = (RLVector2F){ exRandomFloat(-250, 250), exRandomFloat(-250, 250) };
            robots[count].Color = rlColorFromHSV(exRandomFloat(0, 360), 0.3f, 1);
        }

        RLVector2F window = rlGetWindowSize();
        float time = fminf(rlGetFrameTime(), 0.05f);
        for (int i = 0; i < count; i++)
        {
            Robot* robot = &robots[i];
            robot->Position = rlVector2FAdd(robot->Position, rlVector2FScale(robot->Speed, time));
            if ((robot->Position.X < 0 && robot->Speed.X < 0) || (robot->Position.X > window.X - 32 && robot->Speed.X > 0)) robot->Speed.X = -robot->Speed.X;
            if ((robot->Position.Y < 0 && robot->Speed.Y < 0) || (robot->Position.Y > window.Y - 32 && robot->Speed.Y > 0)) robot->Speed.Y = -robot->Speed.Y;
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < count; i++)
            rlDrawTextureRect(sheet, (RLRectangle2F){ i % 6 * 32.0f, 0, robots[i].Speed.X > 0 ? 32.0f : -32.0f, 32 }, (RLRectangle2F){ robots[i].Position.X, robots[i].Position.Y, 32, 32 }, robots[i].Color);

        rlDrawRectangle((RLRectangle2F){ 0, 0, 960, 40 }, BLACK);
        rlDrawText(NULL, exText("%d robots, hold the left button for more", count), (RLPoint2F){ 20, 10 }, 20, GREEN);
        rlDrawFPS((RLPoint2F){ 860, 10 }, LIME);

        rlEndFrame();
    }

    rlDestroyTexture(sheet);
    rlMemFree(robots);
    rlShutdown();
    return 0;
}
