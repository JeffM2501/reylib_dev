// Nuklear brings its own stb libraries. Like this, a program can also have them.
#define STBTT_STATIC
#define STBRP_STATIC

#define NK_IMPLEMENTATION
#include "reylib_nuklear.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define DEFAULT_FONT_SIZE 13.0f

// In seconds, and in window coordinates
#define DOUBLE_CLICK_TIME 0.4
#define DOUBLE_CLICK_DISTANCE 5.0f

typedef struct NuklearState
{
    bool IsReady;
    struct nk_context Context;
    struct nk_font_atlas Atlas;
    RLTexture FontTexture;
    struct nk_draw_null_texture WhitePixel;     // For everything that has no texture

    // What is drawn, they keep their memory for the next frame
    struct nk_buffer Commands;
    struct nk_buffer Vertices;
    struct nk_buffer Indices;

    bool IsReleaseLate[NK_BUTTON_MAX];          // See AddMouseButton
    double LastClickTime;
    RLPoint2F LastClickPosition;

    bool HasStartedTextInput;                   // To only stop it if the program did not start it itself
}NuklearState;

static NuklearState State;

static void CopyToClipboard(nk_handle userData, const char* text, int length)
{
    (void)userData;
    if (length <= 0)
        return;

    char* copy = rlMemAlloc((size_t)length + 1);
    if (!copy)
        return;

    memcpy(copy, text, (size_t)length);
    copy[length] = 0;
    rlSetClipboardText(copy);
    rlMemFree(copy);
}

static void PasteFromClipboard(nk_handle userData, struct nk_text_edit* edit)
{
    (void)userData;
    const char* text = rlGetClipboardText();
    if (text[0])
        nk_textedit_paste(edit, text, (int)strlen(text));
}

static struct nk_context* Setup(RLNuklearFontCallback loadFonts, float fontSize)
{
    rlNuklearShutdown();
    if (!rlIsWindowReady())
        return NULL;

    // Where a unit in the window is several pixels, the system already does a part of the scale
    RLVector2F size = rlGetWindowSize();
    RLVector2F pixels = rlGetWindowPixelSize();
    float density = size.X > 0 && pixels.X > 0 ? pixels.X / size.X : 1;
    if (!(fontSize > 0))
        fontSize = roundf(DEFAULT_FONT_SIZE * rlGetWindowScale() / density);

    nk_font_atlas_init_default(&State.Atlas);
    nk_font_atlas_begin(&State.Atlas);
    struct nk_font* font = loadFonts ? loadFonts(&State.Atlas, density) : NULL;
    if (!font)
        font = nk_font_atlas_add_default(&State.Atlas, fontSize * density, NULL);

    int width = 0, height = 0;
    const void* baked = nk_font_atlas_bake(&State.Atlas, &width, &height, NK_FONT_ATLAS_RGBA32);
    if (baked)
    {
        RLImage image = { (void*)baked, (uint32_t)width, (uint32_t)height, RLPF_RGBA8 };    // Still belongs to the atlas
        State.FontTexture = rlLoadTextureFromImage(image);
    }

    // Also frees the pixels
    nk_font_atlas_end(&State.Atlas, nk_handle_ptr(&State.FontTexture), &State.WhitePixel);

    if (!State.FontTexture.Texture || !nk_init_default(&State.Context, &font->handle))
    {
        rlDestroyTexture(State.FontTexture);
        nk_font_atlas_clear(&State.Atlas);
        memset(&State, 0, sizeof(State));
        return NULL;
    }

    for (struct nk_font* each = State.Atlas.fonts; each; each = each->next)
        each->handle.height /= density;

    State.Context.clip.copy = CopyToClipboard;
    State.Context.clip.paste = PasteFromClipboard;
    nk_buffer_init_default(&State.Commands);
    nk_buffer_init_default(&State.Vertices);
    nk_buffer_init_default(&State.Indices);
    State.LastClickTime = -DOUBLE_CLICK_TIME;
    State.IsReady = true;
    return &State.Context;
}

struct nk_context* rlNuklearSetup(float fontSize)
{
    return Setup(NULL, fontSize);
}

struct nk_context* rlNuklearSetupWithFonts(RLNuklearFontCallback loadFonts)
{
    return Setup(loadFonts, 0);
}

static void StopTextInput(void)
{
    if (State.HasStartedTextInput)
        rlStopTextInput();
    State.HasStartedTextInput = false;
}

void rlNuklearShutdown(void)
{
    if (!State.IsReady)
        return;

    StopTextInput();
    nk_buffer_free(&State.Commands);
    nk_buffer_free(&State.Vertices);
    nk_buffer_free(&State.Indices);
    nk_free(&State.Context);
    nk_font_atlas_clear(&State.Atlas);
    rlDestroyTexture(State.FontTexture);
    memset(&State, 0, sizeof(State));
}

//----------------------------------------------------------------------------------
// Input
//----------------------------------------------------------------------------------

// Nuklear counts how often a key changed. Pressed is also true when the system repeats the key.
static void AddKey(enum nk_keys key, bool isDown, bool isPressed)
{
    struct nk_context* context = &State.Context;
    bool wasDown = context->input.keyboard.keys[key].down;

    if (isPressed)
    {
        if (wasDown)
            nk_input_key(context, key, false);
        nk_input_key(context, key, true);
        wasDown = true;
    }

    if (wasDown != isDown)
        nk_input_key(context, key, isDown);
}

// Two keys that do the same
static void AddKeys(enum nk_keys key, RLKeyboardPhysicalKey first, RLKeyboardPhysicalKey second, bool isEnabled)
{
    bool isDown = rlIsPhysicalKeyDown(first) || rlIsPhysicalKeyDown(second);
    bool isPressed = rlIsPhysicalKeyPressed(first) || rlIsPhysicalKeyPressed(second) || rlIsPhysicalKeyRepeated(first) || rlIsPhysicalKeyRepeated(second);
    AddKey(key, isEnabled && isDown, isEnabled && isPressed);
}

static void AddShortcut(enum nk_keys key, RLKeyboardLogicalKey letter, RLKeyboardPhysicalKey place, bool isEnabled)
{
    // Keyboards without latin letters have it in the same place as a US keyboard
    RLKeyboardPhysicalKey physical = rlGetPhysicalKey(letter);
    if (physical == RLPK_UNKNOWN)
        physical = place;
    AddKeys(key, physical, physical, isEnabled);
}

static void AddKeyboard(void)
{
    bool isShift = rlIsPhysicalKeyDown(RLPK_LSHIFT) || rlIsPhysicalKeyDown(RLPK_RSHIFT);
#if defined(__APPLE__)
    bool isCommand = rlIsPhysicalKeyDown(RLPK_LGUI) || rlIsPhysicalKeyDown(RLPK_RGUI);
#else
    bool isCommand = rlIsPhysicalKeyDown(RLPK_LCTRL) || rlIsPhysicalKeyDown(RLPK_RCTRL);
    if (rlIsPhysicalKeyDown(RLPK_RALT))
        isCommand = false;      // AltGr is reported as Ctrl and Alt on some systems
#endif

    AddKeys(NK_KEY_SHIFT, RLPK_LSHIFT, RLPK_RSHIFT, true);
    AddKeys(NK_KEY_CTRL, RLPK_LCTRL, RLPK_RCTRL, true);
    AddKeys(NK_KEY_DEL, RLPK_DELETE, RLPK_DELETE, true);
    AddKeys(NK_KEY_ENTER, RLPK_RETURN, RLPK_KP_ENTER, true);
    AddKeys(NK_KEY_TAB, RLPK_TAB, RLPK_TAB, true);
    AddKeys(NK_KEY_BACKSPACE, RLPK_BACKSPACE, RLPK_BACKSPACE, true);
    AddKeys(NK_KEY_UP, RLPK_UP, RLPK_UP, true);
    AddKeys(NK_KEY_DOWN, RLPK_DOWN, RLPK_DOWN, true);
    AddKeys(NK_KEY_LEFT, RLPK_LEFT, RLPK_LEFT, !isCommand);
    AddKeys(NK_KEY_RIGHT, RLPK_RIGHT, RLPK_RIGHT, !isCommand);
    AddKeys(NK_KEY_TEXT_WORD_LEFT, RLPK_LEFT, RLPK_LEFT, isCommand);
    AddKeys(NK_KEY_TEXT_WORD_RIGHT, RLPK_RIGHT, RLPK_RIGHT, isCommand);
    AddKeys(NK_KEY_TEXT_LINE_START, RLPK_HOME, RLPK_HOME, !isCommand);
    AddKeys(NK_KEY_TEXT_LINE_END, RLPK_END, RLPK_END, !isCommand);
    AddKeys(NK_KEY_TEXT_START, RLPK_HOME, RLPK_HOME, isCommand);
    AddKeys(NK_KEY_TEXT_END, RLPK_END, RLPK_END, isCommand);
    AddKeys(NK_KEY_SCROLL_START, RLPK_HOME, RLPK_HOME, true);
    AddKeys(NK_KEY_SCROLL_END, RLPK_END, RLPK_END, true);
    AddKeys(NK_KEY_SCROLL_UP, RLPK_PAGEUP, RLPK_PAGEUP, true);
    AddKeys(NK_KEY_SCROLL_DOWN, RLPK_PAGEDOWN, RLPK_PAGEDOWN, true);

    AddShortcut(NK_KEY_COPY, RLVK_C, RLPK_C, isCommand);
    AddShortcut(NK_KEY_CUT, RLVK_X, RLPK_X, isCommand);
    AddShortcut(NK_KEY_PASTE, RLVK_V, RLPK_V, isCommand);
    AddShortcut(NK_KEY_TEXT_SELECT_ALL, RLVK_A, RLPK_A, isCommand);
    AddShortcut(NK_KEY_TEXT_UNDO, RLVK_Z, RLPK_Z, isCommand && !isShift);
    AddShortcut(NK_KEY_TEXT_REDO, isShift ? RLVK_Z : RLVK_Y, isShift ? RLPK_Z : RLPK_Y, isCommand);

    const char* text = rlGetTextInput();
    uint32_t codepoint = 0;
    while ((codepoint = rlGetNextCodepoint(&text)) != 0)
        nk_input_unicode(&State.Context, codepoint);
}

static void AddMouseButton(RLMouseButton button, enum nk_buttons target, int x, int y)
{
    struct nk_context* context = &State.Context;
    bool isDown = rlIsMouseButtonDown(button);
    bool wasPressed = rlIsMouseButtonPressed(button);

    if (State.IsReleaseLate[target])
    {
        State.IsReleaseLate[target] = false;
        nk_input_button(context, target, x, y, false);
    }

    // Nuklear does not see a click that is over within one frame, so it ends in the next one
    if (wasPressed && !isDown)
    {
        nk_input_button(context, target, x, y, true);
        State.IsReleaseLate[target] = true;
        return;
    }

    if (wasPressed)
        nk_input_button(context, target, x, y, false);
    nk_input_button(context, target, x, y, isDown);
}

static void AddMouse(void)
{
    struct nk_context* context = &State.Context;
    RLPoint2F position = rlGetMousePosition();
    bool isDragging = rlIsMouseButtonDown(RLMB_LEFT) || rlIsMouseButtonDown(RLMB_RIGHT) || rlIsMouseButtonDown(RLMB_MIDDLE);

    // Far away from every window. While it is locked it turns the camera of a game.
    if (rlIsCursorLocked() || (!rlIsCursorInWindow() && !isDragging))
        position = (RLPoint2F){ -100000, -100000 };

    int x = (int)floorf(position.X);
    int y = (int)floorf(position.Y);
    nk_input_motion(context, x, y);

    AddMouseButton(RLMB_LEFT, NK_BUTTON_LEFT, x, y);
    AddMouseButton(RLMB_MIDDLE, NK_BUTTON_MIDDLE, x, y);
    AddMouseButton(RLMB_RIGHT, NK_BUTTON_RIGHT, x, y);

    nk_input_button(context, NK_BUTTON_DOUBLE, x, y, false);
    if (rlIsMouseButtonPressed(RLMB_LEFT))
    {
        bool isNear = fabsf(position.X - State.LastClickPosition.X) < DOUBLE_CLICK_DISTANCE && fabsf(position.Y - State.LastClickPosition.Y) < DOUBLE_CLICK_DISTANCE;
        bool isDouble = isNear && rlGetTime() - State.LastClickTime < DOUBLE_CLICK_TIME;
        if (isDouble)
            nk_input_button(context, NK_BUTTON_DOUBLE, x, y, true);

        // A third click begins again
        State.LastClickTime = isDouble ? -DOUBLE_CLICK_TIME : rlGetTime();
        State.LastClickPosition = position;
    }

    RLVector2F wheel = rlGetMouseWheelMove();
    nk_input_scroll(context, nk_vec2(wheel.X, wheel.Y));
}

void rlNuklearBegin(void)
{
    if (!State.IsReady)
        return;

    State.Context.delta_time_seconds = rlGetFrameTime();
    nk_input_begin(&State.Context);
    AddKeyboard();
    AddMouse();
    nk_input_end(&State.Context);
}

bool rlNuklearWantsMouse(void)
{
    return State.IsReady && nk_item_is_any_active(&State.Context);
}

bool rlNuklearWantsKeyboard(void)
{
    if (!State.IsReady)
        return false;

    for (const struct nk_window* window = State.Context.begin; window; window = window->next)
    {
        if (window->flags & (NK_WINDOW_HIDDEN | NK_WINDOW_CLOSED | NK_WINDOW_MINIMIZED))
            continue;

        for (const struct nk_window* part = window; part; part = part->popup.win)
        {
            if (part->edit.active || (part->property.active && part->property.state == NK_PROPERTY_EDIT))
                return true;
        }
    }
    return false;
}

//----------------------------------------------------------------------------------
// Drawing
//----------------------------------------------------------------------------------

struct nk_image rlNuklearImage(const RLTexture* texture)
{
    return nk_image_ptr((void*)texture);
}

struct nk_image rlNuklearImageRect(const RLTexture* texture, RLRectangle2F sourceRect)
{
    struct nk_rect area = nk_rect(sourceRect.X, sourceRect.Y, sourceRect.Width, sourceRect.Height);
    return nk_subimage_ptr((void*)texture, (nk_ushort)texture->Bounds.Width, (nk_ushort)texture->Bounds.Height, area);
}

static void Draw(void)
{
    static const struct nk_draw_vertex_layout_element layout[] =
    {
        { NK_VERTEX_POSITION, NK_FORMAT_FLOAT, offsetof(RLVertex2D, Position) },
        { NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, offsetof(RLVertex2D, TexCoord) },
        { NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, offsetof(RLVertex2D, Color) },
        { NK_VERTEX_LAYOUT_END }
    };

    struct nk_convert_config config = { 0 };
    config.vertex_layout = layout;
    config.vertex_size = sizeof(RLVertex2D);
    config.vertex_alignment = NK_ALIGNOF(RLVertex2D);
    config.tex_null = State.WhitePixel;
    config.circle_segment_count = 22;
    config.curve_segment_count = 22;
    config.arc_segment_count = 22;
    config.global_alpha = 1.0f;
    config.shape_AA = NK_ANTI_ALIASING_ON;
    config.line_AA = NK_ANTI_ALIASING_ON;

    if (nk_convert(&State.Context, &State.Commands, &State.Vertices, &State.Indices, &config) != NK_CONVERT_SUCCESS)
        return;

    const RLVertex2D* vertices = nk_buffer_memory_const(&State.Vertices);
    const nk_draw_index* indices = nk_buffer_memory_const(&State.Indices);

    const struct nk_draw_command* command;
    nk_draw_foreach(command, &State.Context, &State.Commands)
    {
        if (command->elem_count == 0)
            continue;

        rlBeginScissor((RLRectangle2F){ command->clip_rect.x, command->clip_rect.y, command->clip_rect.w, command->clip_rect.h });
        rlDrawTriangles((const RLTexture*)command->texture.ptr, vertices, State.Context.draw_list.vertex_count, indices, command->elem_count);
        indices += command->elem_count;
    }

    rlEndScissor();
}

void rlNuklearEnd(void)
{
    if (!State.IsReady)
        return;

    Draw();

    // Nuklear does not say when it wants text, and only knows it after the windows
    if (!rlNuklearWantsKeyboard())
        StopTextInput();
    else if (!rlIsTextInputActive())
    {
        rlStartTextInput();
        State.HasStartedTextInput = true;
    }

    nk_buffer_clear(&State.Commands);
    nk_buffer_clear(&State.Vertices);
    nk_buffer_clear(&State.Indices);
    nk_clear(&State.Context);
}
