// rounded_rectangle.c : Boxes with a shadow, and another radius for each corner

#include "examples.h"
#include "rounded_box.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - rounded rectangle", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&RoundedBoxShader);
    float radii[4] = { 20, 60, 10, 90 }, border = 6, shadow = 25;
    const char* const names[4] = { "Upper left", "Upper right", "Lower right", "Lower left" };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 4; i++)
            radii[i] = exSlider((RLRectangle2F){ 20, 60 + i * 40.0f, 240, 28 }, names[i], radii[i], 0, 130);
        border = exSlider((RLRectangle2F){ 20, 240, 240, 28 }, "Border", border, 0, 40);
        shadow = exSlider((RLRectangle2F){ 20, 280, 240, 28 }, "Shadow", shadow, 0, 60);

        const RLVector4F box = { 360, 120, 500, 280 }, corners = { radii[0], radii[1], radii[2], radii[3] };
        rlSetShaderVector4F(shader, "Box", box);
        rlSetShaderVector4F(shader, "Radii", corners);
        rlSetShaderFloat(shader, "Border", border);
        rlSetShaderColor(shader, "BorderColor", DARKBLUE);
        rlSetShaderFloat(shader, "Shadow", shadow);

        // Larger than the box, so that there is room for the shadow
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ box.X - 100, box.Y - 100, box.Z + 200, box.W + 200 }, SKYBLUE);
        rlEndShader();
        rlDrawText(NULL, "The radius of every corner", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
