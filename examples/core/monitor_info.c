// monitor_info.c : All monitors, and where the window is

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - monitor info", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        uint32_t count = rlGetMonitorCount();
        for (uint32_t i = 0; i < count && i < 9; i++)
            if (rlIsPhysicalKeyPressed((RLKeyboardPhysicalKey)(RLPK_1 + i)))
                rlSetWindowMonitor(i);

        // Everything has to fit into the lower part of the window
        RLPoint2F low = { 1e9f, 1e9f }, high = { -1e9f, -1e9f };
        for (uint32_t i = 0; i < count; i++)
        {
            RLRectangle2F bounds = rlGetMonitor(i).Bounds;
            low = rlVector2FMin(low, (RLPoint2F){ bounds.X, bounds.Y });
            high = rlVector2FMax(high, (RLPoint2F){ bounds.X + bounds.Width, bounds.Y + bounds.Height });
        }
        float scale = fminf(900 / (high.X - low.X), 420 / (high.Y - low.Y));

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Press the number of a monitor to move the window there", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        for (uint32_t i = 0; i < count; i++)
        {
            RLMonitor monitor = rlGetMonitor(i);
            RLRectangle2F place = { 30 + (monitor.Bounds.X - low.X) * scale, 90 + (monitor.Bounds.Y - low.Y) * scale, monitor.Bounds.Width * scale, monitor.Bounds.Height * scale };
            rlDrawRectangle(place, i == rlGetWindowMonitor() ? SKYBLUE : LIGHTGRAY);
            rlDrawRectangleOutline(place, 3, DARKGRAY);
            rlDrawText(NULL, exText("%u: %s", i + 1, monitor.Name ? monitor.Name : ""), (RLPoint2F){ place.X + 12, place.Y + 12 }, 20, BLACK);
            rlDrawText(NULL, exText("%.0f x %.0f pixels, %.0f Hz, %.0f%%", monitor.PixelSize.X, monitor.PixelSize.Y, monitor.RefreshRate, monitor.Scale * 100), (RLPoint2F){ place.X + 12, place.Y + 38 }, 10, BLACK);
        }

        RLPoint2F window = rlGetWindowPosition();
        RLVector2F size = rlGetWindowSize();
        rlDrawRectangle((RLRectangle2F){ 30 + (window.X - low.X) * scale, 90 + (window.Y - low.Y) * scale, size.X * scale, size.Y * scale }, rlColorAlpha(RED, 0.5f));

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
