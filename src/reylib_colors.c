#include "reylib_colors.h"
#include "reylib_math.h"

static unsigned char ToByte(float value)
{
    return (unsigned char)(rlClamp(value, 0, 1) * 255 + 0.5f);
}

RLColor rlColorFromInt(uint32_t value)
{
    return (RLColor) { (unsigned char)(value >> 24), (unsigned char)(value >> 16), (unsigned char)(value >> 8), (unsigned char)value };
}

RLVector4F rlColorToVector(RLColor color)
{
    return (RLVector4F) { color.R / 255.0f, color.G / 255.0f, color.B / 255.0f, color.A / 255.0f };
}

RLColor rlColorFromVector(RLVector4F color)
{
    return (RLColor) { ToByte(color.X), ToByte(color.Y), ToByte(color.Z), ToByte(color.W) };
}

RLVector3F rlColorToHSV(RLColor color)
{
    RLVector4F rgb = rlColorToVector(color);
    float largest = fmaxf(rgb.X, fmaxf(rgb.Y, rgb.Z));
    float smallest = fminf(rgb.X, fminf(rgb.Y, rgb.Z));
    float range = largest - smallest;

    RLVector3F hsv = { 0, 0, largest };
    if (range <= 0)
        return hsv;

    hsv.Y = range / largest;

    if (largest == rgb.X)
        hsv.X = (rgb.Y - rgb.Z) / range;
    else if (largest == rgb.Y)
        hsv.X = 2 + (rgb.Z - rgb.X) / range;
    else
        hsv.X = 4 + (rgb.X - rgb.Y) / range;

    hsv.X *= 60;
    if (hsv.X < 0)
        hsv.X += 360;
    return hsv;
}

// The distance on the color wheel decides how much of a channel there is
static float GetHueChannel(float hue, float offset, float saturation, float value)
{
    float place = fmodf(offset + hue / 60, 6);
    if (place < 0)
        place += 6;

    return value - value * saturation * rlClamp(fminf(place, 4 - place), 0, 1);
}

RLColor rlColorFromHSV(float hue, float saturation, float value)
{
    saturation = rlClamp(saturation, 0, 1);
    value = rlClamp(value, 0, 1);

    return rlColorFromVector((RLVector4F)
    {
        GetHueChannel(hue, 5, saturation, value),
        GetHueChannel(hue, 3, saturation, value),
        GetHueChannel(hue, 1, saturation, value),
        1
    });
}

RLColor rlColorAlpha(RLColor color, float alpha)
{
    color.A = ToByte(alpha);
    return color;
}

RLColor rlColorTint(RLColor color, RLColor tint)
{
    return (RLColor)
    {
        (unsigned char)((color.R * tint.R + 127) / 255),
        (unsigned char)((color.G * tint.G + 127) / 255),
        (unsigned char)((color.B * tint.B + 127) / 255),
        (unsigned char)((color.A * tint.A + 127) / 255)
    };
}

RLColor rlColorBrightness(RLColor color, float factor)
{
    factor = rlClamp(factor, -1, 1);
    RLColor end = factor < 0 ? BLACK : WHITE;
    end.A = color.A;
    return rlColorLerp(color, end, fabsf(factor));
}

RLColor rlColorContrast(RLColor color, float contrast)
{
    float scale = 1 + rlClamp(contrast, -1, 1);
    scale *= scale;

    RLVector4F result = rlColorToVector(color);
    result.X = (result.X - 0.5f) * scale + 0.5f;
    result.Y = (result.Y - 0.5f) * scale + 0.5f;
    result.Z = (result.Z - 0.5f) * scale + 0.5f;
    return rlColorFromVector(result);
}

RLColor rlColorLerp(RLColor start, RLColor end, float amount)
{
    amount = rlClamp(amount, 0, 1);
    return (RLColor)
    {
        (unsigned char)(start.R + (end.R - start.R) * amount + 0.5f),
        (unsigned char)(start.G + (end.G - start.G) * amount + 0.5f),
        (unsigned char)(start.B + (end.B - start.B) * amount + 0.5f),
        (unsigned char)(start.A + (end.A - start.A) * amount + 0.5f)
    };
}

RLColor rlColorAlphaBlend(RLColor background, RLColor color)
{
    RLVector4F back = rlColorToVector(background);
    RLVector4F front = rlColorToVector(color);

    float backAmount = back.W * (1 - front.W);
    float alpha = front.W + backAmount;
    if (alpha <= 0)
        return BLANK;

    return rlColorFromVector((RLVector4F)
    {
        (front.X * front.W + back.X * backAmount) / alpha,
        (front.Y * front.W + back.Y * backAmount) / alpha,
        (front.Z * front.W + back.Z * backAmount) / alpha,
        alpha
    });
}
