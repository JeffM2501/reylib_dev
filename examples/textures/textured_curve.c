// textured_curve.c : A road that follows a curve, and can be changed

#include "examples.h"

#define PARTS 48

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - textured curve", RLWF_RESIZABLE))
        return 1;

    RLPoint2F points[4] = { { 100, 420 }, { 260, 60 }, { 700, 520 }, { 860, 120 } };
    int held = -1;

    // Two vertices for each step along the road
    RLMeshData data = rlNewMeshData((PARTS + 1) * 2, PARTS * 6);
    for (uint32_t i = 0; data.Indices && i < PARTS; i++)
    {
        const uint32_t corners[6] = { 0, 1, 2, 2, 1, 3 };
        for (int j = 0; j < 6; j++)
            data.Indices[i * 6 + j] = i * 2 + corners[j];
    }
    RLMesh road = rlLoadMeshFromData(data);

    RLImage image = rlNewImage(64, 64, false, DARKGRAY);
    rlBeginImage(image);
    rlDrawRectangle((RLRectangle2F){ 4, 0, 4, 64 }, WHITE);
    rlDrawRectangle((RLRectangle2F){ 56, 0, 4, 64 }, WHITE);
    rlDrawRectangle((RLRectangle2F){ 30, 8, 4, 36 }, GOLD);
    rlEndImage();
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(image);
    material.Texture.Wrap = RLTW_REPEAT;
    material.IsTwoSided = true;

    RLCamera3D camera = { 0 };
    camera.Projection = RLCP_ORTHOGRAPHIC;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition();
        for (int i = 0; i < 4; i++)
            if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointCircle(mouse, points[i], 20))
                held = i;
        if (!rlIsMouseButtonDown(RLMB_LEFT))
            held = -1;
        if (held >= 0)
            points[held] = mouse;

        float length = 0;
        RLPoint2F before = points[0];
        for (uint32_t i = 0; data.Vertices && i <= PARTS; i++)
        {
            float amount = (float)i / PARTS;
            RLPoint2F here = rlGetSplinePointBezierCubic(points[0], points[1], points[2], points[3], amount);
            RLPoint2F ahead = rlGetSplinePointBezierCubic(points[0], points[1], points[2], points[3], amount + 0.01f);
            RLVector2F way = rlVector2FNormalize(rlVector2FSubtract(ahead, here));
            length += rlVector2FDistance(before, here);
            before = here;
            for (int j = 0; j < 2; j++)
            {
                // Y goes up in 3d, and down in the window
                RLPoint2F side = rlVector2FAdd(here, rlVector2FScale((RLPoint2F){ -way.Y, way.X }, j ? -32.0f : 32.0f));
                data.Vertices[i * 2 + j].Position = (RLPoint3F){ side.X, -side.Y, 0 };
                data.Vertices[i * 2 + j].TexCoord = (RLVector2F){ (float)j, length / 64 };
                data.Vertices[i * 2 + j].Color = WHITE;
            }
        }
        rlUpdateMesh(&road, data.Vertices, data.VertexCount, 0);

        // So that the coordinates are the same as in the window
        RLVector2F window = rlGetWindowSize();
        camera.Position = (RLPoint3F){ window.X / 2, -window.Y / 2, 100 };
        camera.Target = (RLPoint3F){ window.X / 2, -window.Y / 2, 0 };
        camera.FieldOfView = window.Y;

        rlClearBackground(LIME);
        rlBeginCamera3D(&camera);
        rlDrawMesh(&road, &material, NULL);
        rlEndCamera3D();

        rlDrawLineStrip(points, 4, false, 1, rlColorAlpha(WHITE, 0.5f));
        for (int i = 0; i < 4; i++)
            rlDrawCircle(points[i], 10, i == held ? RED : WHITE);
        rlDrawText(NULL, "Move the points with the mouse", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyMeshData(data);
    rlDestroyMesh(road);
    rlDestroyTexture(material.Texture);
    rlShutdown();
    return 0;
}
