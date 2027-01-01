// render_target.c : Draws to a texture, and then that texture

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - render target", RLWF_RESIZABLE))
        return 1;

    RLRenderTarget target = rlCreateRenderTarget(300, 300);
    RLPoint2F ball = (RLPoint2F){ 150, 150 };
    RLVector2F speed = (RLVector2F){ 170, 130 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        ball = rlVector2FAdd(ball, rlVector2FScale(speed, rlGetFrameTime()));
        if ((ball.X < 30 && speed.X < 0) || (ball.X > 270 && speed.X > 0)) speed.X = -speed.X;
        if ((ball.Y < 30 && speed.Y < 0) || (ball.Y > 270 && speed.Y > 0)) speed.Y = -speed.Y;

        rlBeginRenderTarget(target);
        rlClearBackground(SKYBLUE);
        rlDrawRectangleOutline((RLRectangle2F){ 0, 0, 300, 300 }, 6, DARKBLUE);
        rlDrawCircle(ball, 30, MAROON);
        rlEndRenderTarget();

        RLTransform2D turned = { { 330, 120 }, (float)rlGetTime() * 30, { 1, 1 } };
        rlClearBackground(RAYWHITE);
        rlDrawTextureAtTransform(target.Texture, turned, (RLPoint2F){ 150, 150 }, WHITE);
        rlDrawTexture(target.Texture, (RLRectangle2F){ 20, 400, 120, 120 }, WHITE);
        rlDrawTextureRect(target.Texture, (RLRectangle2F){ 0, 0, -300, 300 }, (RLRectangle2F){ 820, 400, 120, 120 }, ORANGE);
        rlDrawText(NULL, "One render target, drawn three times", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyRenderTarget(target);
    rlShutdown();
    return 0;
}
