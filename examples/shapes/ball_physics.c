// ball_physics.c : Throw balls around with the mouse

#include "examples.h"

#define MAX_BALLS 200

typedef struct Ball
{
    RLPoint2F Position;
    RLVector2F Speed;
    float Radius;
    RLColor Color;
}Ball;

static Ball MakeBall(RLPoint2F position)
{
    Ball ball;
    ball.Position = position;
    ball.Speed = (RLVector2F){ exRandomFloat(-200, 200), exRandomFloat(-200, 200) };
    ball.Radius = exRandomFloat(12, 40);
    ball.Color = rlColorFromHSV(exRandomFloat(0, 360), 0.6f, 0.9f);
    return ball;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - ball physics", RLWF_RESIZABLE))
        return 1;

    static Ball balls[MAX_BALLS];
    int count = 0, held = -1;
    while (count < 12)
        balls[count++] = MakeBall((RLPoint2F){ exRandomFloat(50, 900), exRandomFloat(50, 300) });

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = fminf(rlGetFrameTime(), 0.03f);
        RLVector2F window = rlGetWindowSize();
        RLPoint2F mouse = rlGetMousePosition();

        if (rlIsMouseButtonPressed(RLMB_LEFT))
            for (int i = 0; i < count; i++)
                if (rlCheckCollisionPointCircle(mouse, balls[i].Position, balls[i].Radius))
                    held = i;
        if (rlIsMouseButtonReleased(RLMB_LEFT))
            held = -1;
        if (rlIsMouseButtonPressed(RLMB_RIGHT) && count < MAX_BALLS)
            balls[count++] = MakeBall(mouse);

        for (int i = 0; i < count; i++)
        {
            Ball* ball = &balls[i];
            if (i == held)
            {
                // It follows the mouse, and keeps that speed when it is let go
                ball->Speed = rlVector2FScale(rlVector2FSubtract(mouse, ball->Position), 12);
                ball->Position = rlVector2FAdd(ball->Position, rlVector2FScale(ball->Speed, time));
                continue;
            }
            ball->Speed.Y += 600 * time;
            ball->Speed = rlVector2FScale(ball->Speed, 1 - 0.2f * time);
            ball->Position = rlVector2FAdd(ball->Position, rlVector2FScale(ball->Speed, time));
            if ((ball->Position.X < ball->Radius && ball->Speed.X < 0) || (ball->Position.X > window.X - ball->Radius && ball->Speed.X > 0))
                ball->Speed.X *= -0.8f;
            if (ball->Position.Y > window.Y - ball->Radius && ball->Speed.Y > 0)
                ball->Speed.Y *= -0.7f;
            ball->Position = rlVector2FClamp(ball->Position, (RLPoint2F){ ball->Radius, -2000 }, (RLPoint2F){ window.X - ball->Radius, window.Y - ball->Radius });
        }

        // Balls push each other away. Heavy ones move less.
        for (int i = 0; i < count; i++)
        {
            for (int j = i + 1; j < count; j++)
            {
                Ball *a = &balls[i], *b = &balls[j];
                RLVector2F way = rlVector2FSubtract(b->Position, a->Position);
                float distance = rlVector2FLength(way), overlap = a->Radius + b->Radius - distance;
                if (overlap <= 0 || distance < 0.001f)
                    continue;
                way = rlVector2FScale(way, 1 / distance);
                float massA = a->Radius * a->Radius, massB = b->Radius * b->Radius, share = massB / (massA + massB);
                a->Position = rlVector2FSubtract(a->Position, rlVector2FScale(way, overlap * share));
                b->Position = rlVector2FAdd(b->Position, rlVector2FScale(way, overlap * (1 - share)));

                float closing = rlVector2FDot(rlVector2FSubtract(a->Speed, b->Speed), way);
                if (closing > 0)
                {
                    a->Speed = rlVector2FSubtract(a->Speed, rlVector2FScale(way, closing * 1.7f * share));
                    b->Speed = rlVector2FAdd(b->Speed, rlVector2FScale(way, closing * 1.7f * (1 - share)));
                }
            }
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < count; i++)
        {
            rlDrawCircle(balls[i].Position, balls[i].Radius, balls[i].Color);
            rlDrawCircleOutline(balls[i].Position, balls[i].Radius, 2, rlColorBrightness(balls[i].Color, -0.3f));
        }
        rlDrawText(NULL, "Throw the balls with the left button, the right one makes more", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
