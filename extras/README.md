Extras
======
Things that many games need, but that are not part of reylib. Nothing here is built unless you ask for it, and the core library never depends on it.

Some extras need another library. Those are not in this repository. Premake downloads them into `external` when you ask for the extra, and git ignores them there.

| Extra | Option for premake | Library | Your program links to |
| --- | --- | --- | --- |
| `imgui` | `--imgui` | [Dear ImGui](https://github.com/ocornut/imgui) 1.93.1, docking branch (MIT) | `reylib_imgui`, `reylib` |
| `nuklear` | `--nuklear` | [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) 4.13.4 (MIT or public domain) | `reylib_nuklear`, `reylib` |

```
premake5 vs2022 --imgui --nuklear
```
This adds the libraries and an example for each, `imgui_example` and `nuklear_example`, in the group `extras`. Without the option an extra is never part of the build, even if its library is already in `external`. So give the options every time you run premake. The `build-` scripts for Windows take them too, for example `build-VisualStudio2022.bat --imgui`.

Without the download, for example with your own version, put the files into `external/imgui-1.93.1-docking` or `external/nuklear-4.13.4` yourself, and still give the option. To use an extra without premake, compile the files in its folder and those of its library with your program.

Dear ImGui
----------
For tools, editors and debug windows, in C++. The functions are those of [rlImGui](https://github.com/raylib-extras/rlImGui), with reylib types.
```cpp
#include "reylib_imgui.h"
#include "imgui.h"

rlImGuiSetup(true);                                 // after rlInitApp, true is dark

// every frame, after drawing the game
rlImGuiBegin();
ImGui::Begin("Debug");
ImGui::SliderFloat("Speed", &speed, 0, 10);
rlImGuiImage(texture);
rlImGuiImageFit(view.Texture, true);                // a render target, as large as the window allows
ImGui::End();
rlImGuiEnd();

rlImGuiShutdown();                                  // before rlShutdown
```
- While `ImGui::GetIO().WantCaptureMouse` or `WantCaptureKeyboard` is true, the game should ignore the mouse or keyboard.
- Docking is off until you add `ImGuiConfigFlags_DockingEnable` to `ImGui::GetIO().ConfigFlags`. Windows outside of the main one are not supported, as reylib has only one.
- For gamepads, call `rlInitGamepads` and add `ImGuiConfigFlags_NavEnableGamepad`.
- For your own fonts, use `rlImGuiSetLoadFontsCallback`. Any size works without loading the font again.
- `imgui_impl_reylib.h` is the plain backend, for programs that have their own ImGui context.

Nuklear
-------
A smaller user interface in C.
```c
#include "reylib_nuklear.h"                         // instead of nuklear.h

struct nk_context* ui = rlNuklearSetup(0);          // after rlInitApp, 0 is the normal font size

// every frame, after drawing the game
rlNuklearBegin();
if (nk_begin(ui, "Debug", nk_rect(20, 20, 300, 200), NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_TITLE))
{
    nk_layout_row_dynamic(ui, 30, 1);
    nk_slider_float(ui, 0, &speed, 10, 0.1f);
    nk_image(ui, rlNuklearImage(&texture));         // the texture has to stay in the same place until rlNuklearEnd
}
nk_end(ui);
rlNuklearEnd();

rlNuklearShutdown();                                // before rlShutdown
```
- While `rlNuklearWantsMouse` or `rlNuklearWantsKeyboard` is true, the game should ignore the mouse or keyboard.
- For your own fonts, use `rlNuklearSetupWithFonts`.
- Nuklear only makes its font larger on screens with a high scale. Use `ui->style.font->height` for the height of rows.

Both
----
Draw them last. They go to the window or the current render target, and a camera, blend mode or custom shader that is still on also applies to them.

Adding an extra
---------------
Put the code into `extras/name` and an example into `extras/name/example`. In `premake5.lua`, add it to the group `extras`. If it needs a library, also add that to `EXTRA_LIBRARIES`, with an option of the same name, and its folder to `.gitignore`.
