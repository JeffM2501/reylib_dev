// camera_2d_platformer.c : Several ways for a camera to follow a jumping player

#include "examples.h"

static const RLRectangle2F Platforms[] =
{
    { -400, 400, 2400, 200 }, { 300, 200, 400, 10 }, { 250, 300, 100, 10 }, { 650, 300, 100, 10 }, { 900, 250, 200, 10 }, { 1200, 120, 200, 10 }
};
#define PLATFORM_COUNT (sizeof(Platforms) / sizeof(Platforms[0]))

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 2d platformer", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "In the middle", "Inside of the map", "Smooth", "Only at the edges" };
    RLPoint2F player = (RLPoint2F){ 400, 280 };
    float fall = 0;
    bool isOnGround = false;
    int mode = 0;
    RLCamera2D camera = RLCamera2DIdentity;
    camera.Target = player;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = fminf(rlGetFrameTime(), 0.05f);
        RLVector2F window = rlGetWindowSize();

        player.X += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 300 * time;
        if (rlIsPhysicalKeyDown(RLPK_SPACE) && isOnGround)
            fall = -500;
        fall += 900 * time;

        // Lands on a platform if it goes through its upper edge in this frame
        float next = player.Y + fall * time;
        isOnGround = false;
        for (size_t i = 0; i < PLATFORM_COUNT; i++)
        {
            RLRectangle2F platform = Platforms[i];
            if (fall >= 0 && player.X > platform.X && player.X < platform.X + platform.Width && player.Y <= platform.Y && next >= platform.Y)
            {
                next = platform.Y;
                fall = 0;
                isOnGround = true;
            }
        }
        player.Y = next;
        if (player.Y > 2000)
            player = (RLPoint2F){ 400, 280 };

        if (rlIsPhysicalKeyPressed(RLPK_C))
            mode = (mode + 1) % 4;
        camera.Zoom = rlClamp(camera.Zoom + rlGetMouseWheelMove().Y * 0.1f, 0.5f, 3);
        camera.Offset = rlVector2FScale(window, 0.5f);

        switch (mode)
        {
            case 0: camera.Target = player; break;
            case 1:
            {
                // Half of what can be seen has to fit between the target and the end of the map
                RLVector2F half = rlVector2FScale(window, 0.5f / camera.Zoom);
                camera.Target.X = rlClamp(player.X, -400 + half.X, fmaxf(-400 + half.X, 2000 - half.X));
                camera.Target.Y = fminf(player.Y, 600 - half.Y);
                break;
            }
            case 2: camera.Target = rlVector2FLerp(camera.Target, player, 1 - powf(0.05f, time)); break;
            default:
            {
                RLVector2F room = rlVector2FScale(window, 0.2f / camera.Zoom);
                camera.Target = rlVector2FClamp(camera.Target, rlVector2FSubtract(player, room), rlVector2FAdd(player, room));
                break;
            }
        }

        rlClearBackground(SKYBLUE);
        rlBeginCamera2D(camera);
        for (size_t i = 0; i < PLATFORM_COUNT; i++)
            rlDrawRectangle(Platforms[i], i == 0 ? GRAY : DARKBROWN);
        rlDrawRectangle((RLRectangle2F){ player.X - 20, player.Y - 40, 40, 40 }, RED);
        rlDrawCircle(player, 5, GOLD);
        rlEndCamera2D();

        rlDrawText(NULL, "Arrow keys and Space: move and jump, mouse wheel: zoom", (RLPoint2F){ 20, 20 }, 10, BLACK);
        rlDrawText(NULL, exText("C: %s", names[mode]), (RLPoint2F){ 20, 40 }, 20, BLACK);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
