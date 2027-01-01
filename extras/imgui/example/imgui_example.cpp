// imgui_example.cpp : A game with ImGui windows over it, one of them with a 3D view

#include "reylib.h"
#include "reylib_imgui.h"

#include "imgui.h"

static RLTexture MakeCheckerTexture()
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
    RLCamera3D camera = {};
    camera.Position = { 3, 3, 4 };

    rlBeginRenderTarget(view);
    rlClearBackground(SKYBLUE);
    rlBeginCamera3D(&camera);
    rlDrawGrid(10, 1, GRAY);
    RLMatrix turned = rlMatrixRotateY(angle);
    rlBeginTransform3D(&turned);
    rlDrawCube({ 0, 0.5f, 0 }, { 1, 1, 1 }, color);
    rlDrawCubeOutline({ 0, 0.5f, 0 }, { 1, 1, 1 }, 2, BLACK);
    rlEndTransform3D();
    rlEndCamera3D();
    rlEndRenderTarget();
}

int main()
{
    if (!rlInitAppSimple(1280, 800, "reylib extras - ImGui", RLWF_RESIZABLE | RLWF_HIGHDPI))
        return 1;

    rlInitGamepads();

    rlImGuiSetup(true);
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
#if defined(IMGUI_HAS_DOCK)
    // Windows can be put next to each other and into tabs
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif

    RLTexture checker = MakeCheckerTexture();
    RLRenderTarget view = rlCreateRenderTarget(480, 320);

    RLPoint2F player = { 300, 740 };
    float color[3] = { 0.9f, 0.2f, 0.2f };
    float speed = 1;
    float angle = 0;
    char name[64] = "Player";
    int clicks = 0;
    bool isDemoOpen = true;

    while (!rlWantExit())
    {
        rlBeginFrame();
        rlClearBackground(DARKGRAY);

        // The game only gets the mouse when it is not over a window
        if (rlIsMouseButtonDown(RLMB_LEFT) && !ImGui::GetIO().WantCaptureMouse)
            player = rlGetMousePosition();

        angle += speed * rlGetFrameTime();
        RLColor cubeColor = RLColor::FromFloats(color[0], color[1], color[2]);
        DrawCubeView(view, angle, cubeColor);

        rlDrawCircle(player, 20, cubeColor);
        rlDrawText(nullptr, name, { player.X + 26, player.Y - 10 }, 20, WHITE);

        rlImGuiBegin();

        if (isDemoOpen)
            ImGui::ShowDemoWindow(&isDemoOpen);

        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(400, 320), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Cube"))
            rlImGuiImageFit(view.Texture, true);
        ImGui::End();

        ImGui::SetNextWindowPos(ImVec2(20, 360), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(400, 320), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Settings"))
        {
            ImGui::InputText("Name", name, sizeof(name));
            ImGui::ColorEdit3("Color", color);
            ImGui::SliderFloat("Speed", &speed, 0, 5);
            ImGui::Checkbox("Demo window", &isDemoOpen);
            if (rlImGuiImageButtonSize("Checker", checker, { 64, 64 }))
                clicks++;
            ImGui::SameLine();
            ImGui::Text("Clicked %d times", clicks);
            ImGui::Text("%u FPS, click the background to move", rlGetFPS());
        }
        ImGui::End();

        rlImGuiEnd();

        rlEndFrame();
    }

    rlImGuiShutdown();
    rlDestroyRenderTarget(view);
    rlDestroyTexture(checker);
    rlShutdown();
    return 0;
}
