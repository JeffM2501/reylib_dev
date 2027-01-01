// One number for each square. Those that only 1 and themselves divide are white.
#include "reylib_shader.hlsl"

RL_VALUES
{
    int Columns;
    float SquareSize;
    int First;
};

float4 PixelMain(RLPixel pixel)
{
    int2 square = (int2)floor(pixel.Position.xy / SquareSize);
    int number = First + square.y * Columns + square.x;

    int divisor = 2;
    while (divisor * divisor <= number && number % divisor != 0)
        divisor++;
    bool isPrime = number > 1 && divisor * divisor > number;

    // The others get the color of their smallest divisor
    float3 color = 0.35f + 0.25f * cos(float3(0.0f, 2.1f, 4.2f) + log2((float)divisor) * 2.0f);
    return float4(isPrime ? 1.0f : number < 2 ? 0.0f : color, 1.0f);
}
