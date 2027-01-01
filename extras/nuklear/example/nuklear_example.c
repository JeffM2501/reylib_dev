// nuklear_example.c : A game with Nuklear windows over it, one of them with a 3D view

#include "reylib_nuklear.h"

static RLTexture MakeCheckerTexture(void)
{
    RLImage image = rlNewImage(8, 8, false, ORANGE);
    for (uint32_t i = 0; i < 64; i++)
    {
        if ((i % 8 + i / 8) % 2)
            rlSetImagePixel(image, i % 8, i / 8, DARKBLUE);
    }

    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlDestroyImage(image);
    return texture;
}

static void DrawCubeView(RLRenderTarget view, float angle, RLColor color)
{
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 3, 3, 4 };

    rlBeginRenderTarget(view);
    rlClearBackground(SKYBLUE);
    rlBeginCamera3D(&camera);
    rlDrawGrid(10, 1, GRAY);
    RLMatrix turned = rlMatrixRotateY(angle);
    rlBeginTransform3D(&turned);
    rlDrawCube((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, color);
    rlDrawCubeOutline((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, 2, BLACK);
    rlEndTransform3D();
    rlEndCamera3D();
    rlEndRenderTarget();
}

int main(void)
{
    if (!rlInitAppSimple(1280, 800, "reylib extras - Nuklear", RLWF_RESIZABLE | RLWF_HIGHDPI))
        return 1;

    struct nk_context* ui = rlNuklearSetup(0);
    if (!ui)
    {
        rlShutdown();
        return 1;
    }

    RLTexture checker = MakeCheckerTexture();
    RLRenderTarget view = rlCreateRenderTarget(480, 320);

    RLPoint2F player = { 640, 700 };
    struct nk_colorf color = { 0.9f, 0.2f, 0.2f, 1 };
    float speed = 1;
    float angle = 0;
    char name[64] = "Player";
    int lives = 3;
    int clicks = 0;
    nk_bool isNameVisible = true;

    const nk_flags flags = NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE;
    const float row = ui->style.font->height + 14;

    while (!rlWantExit())
    {
        rlBeginFrame();
        rlClearBackground(DARKGRAY);

        // The game only gets the mouse when it is not over a window
        if (rlIsMouseButtonDown(RLMB_LEFT) && !rlNuklearWantsMouse())
            player = rlGetMousePosition();

        angle += speed * rlGetFrameTime();
        struct nk_color bytes = nk_rgba_cf(color);
        RLColor cubeColor = { bytes.r, bytes.g, bytes.b, 255 };
        DrawCubeView(view, angle, cubeColor);

        rlDrawCircle(player, 20, cubeColor);
        if (isNameVisible)
            rlDrawText(NULL, name, (RLPoint2F){ player.X + 26, player.Y - 10 }, 20, WHITE);

        rlNuklearBegin();

        if (nk_begin(ui, "Cube", nk_rect(20, 20, 420, 330), flags))
        {
            nk_layout_row_dynamic(ui, 260, 1);
            nk_image(ui, rlNuklearImage(&view.Texture));
        }
        nk_end(ui);

        if (nk_begin(ui, "Settings", nk_rect(460, 20, 420, 560), flags))
        {
            nk_layout_row_dynamic(ui, row, 2);
            nk_label(ui, "Name", NK_TEXT_LEFT);
            nk_edit_string_zero_terminated(ui, NK_EDIT_FIELD, name, sizeof(name), nk_filter_default);
            nk_checkbox_label(ui, "Show the name", &isNameVisible);
            nk_property_int(ui, "Lives", 0, &lives, 10, 1, 0.1f);

            nk_label(ui, "Speed", NK_TEXT_LEFT);
            nk_slider_float(ui, 0, &speed, 5, 0.01f);

            nk_layout_row_dynamic(ui, 160, 1);
            color = nk_color_picker(ui, color, NK_RGB);

            nk_layout_row_static(ui, 70, 70, 2);
            if (nk_button_image(ui, rlNuklearImage(&checker)))
                clicks++;
            nk_image(ui, rlNuklearImageRect(&checker, (RLRectangle2F){ 0, 0, 2, 2 }));

            nk_layout_row_dynamic(ui, row, 1);
            nk_labelf(ui, NK_TEXT_LEFT, "Clicked %d times", clicks);
            nk_labelf(ui, NK_TEXT_LEFT, "%u FPS, click the background to move", rlGetFPS());
        }
        nk_end(ui);

        rlNuklearEnd();

        rlEndFrame();
    }

    rlNuklearShutdown();
    rlDestroyRenderTarget(view);
    rlDestroyTexture(checker);
    rlShutdown();
    return 0;
}
