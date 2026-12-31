#include "reylib_input_text.h"
#include "reylib_text.h"

#include "platforms/reylib_platform.h"

// Stand for keys in the edits, typed text never contains control characters
#define EDIT_BACKSPACE '\b'
#define EDIT_PASTE '\x16'

typedef struct TextBuffer
{
    char* Text;
    size_t Size;        // without the 0 at the end
    size_t Capacity;
}TextBuffer;

static TextBuffer Typed = { 0 };

// The typed text and the editing keys in the order they happened
static TextBuffer Edits = { 0 };

// An input method is still working on a word, and uses the keys itself
static bool IsComposing = false;

static char* ClipboardText = NULL;

static void AppendCodepoint(TextBuffer* buffer, uint32_t codepoint)
{
    char bytes[5];
    size_t size = rlCodepointToUTF8(codepoint, bytes);

    if (buffer->Size + size + 1 > buffer->Capacity)
    {
        size_t capacity = SDL_max(buffer->Capacity * 2, 64);
        char* text = SDL_realloc(buffer->Text, capacity);
        if (!text)
            return;

        buffer->Text = text;
        buffer->Capacity = capacity;
    }

    SDL_memcpy(buffer->Text + buffer->Size, bytes, size + 1);
    buffer->Size += size;
}

static void ClearBuffer(TextBuffer* buffer)
{
    buffer->Size = 0;
    if (buffer->Text)
        buffer->Text[0] = 0;
}

static void FreeBuffer(TextBuffer* buffer)
{
    SDL_free(buffer->Text);
    SDL_zerop(buffer);
}

static bool IsControlCharacter(uint32_t codepoint)
{
    return codepoint < 0x20 || (codepoint >= 0x7F && codepoint < 0xA0);
}

static void ProcessKey(const SDL_KeyboardEvent* key)
{
    if (!key->down || IsComposing || !rlIsTextInputActive())
        return;

    if (key->key == SDLK_BACKSPACE)
        AppendCodepoint(&Edits, EDIT_BACKSPACE);

    // AltGr is reported as Ctrl and Alt on some systems
    bool isShortcut = (key->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) && !(key->mod & SDL_KMOD_ALT);
    if (key->key == SDLK_V && isShortcut)
        AppendCodepoint(&Edits, EDIT_PASTE);
}

void rlSdlProcessTextEvents(SDL_Event* event)
{
    switch (event->type)
    {
    case SDL_EVENT_KEY_DOWN:
        ProcessKey(&event->key);
        break;

    case SDL_EVENT_TEXT_EDITING:
        IsComposing = event->edit.text && event->edit.text[0];
        break;

    case SDL_EVENT_TEXT_INPUT:
    {
        IsComposing = false;

        const char* text = event->text.text;
        uint32_t codepoint = 0;
        while ((codepoint = rlGetNextCodepoint(&text)) != 0)
        {
            if (IsControlCharacter(codepoint))
                continue;

            AppendCodepoint(&Typed, codepoint);
            AppendCodepoint(&Edits, codepoint);
        }
        break;
    }

    default:
        break;
    }
}

void rlSdlUpdateTextFrame(void)
{
    ClearBuffer(&Typed);
    ClearBuffer(&Edits);
}

void rlSdlShutdownText(void)
{
    rlStopTextInput();

    FreeBuffer(&Typed);
    FreeBuffer(&Edits);

    SDL_free(ClipboardText);
    ClipboardText = NULL;
}

void rlStartTextInput(void)
{
    if (rlPlatformWindowState.GameWindow && !rlIsTextInputActive())
        SDL_StartTextInput(rlPlatformWindowState.GameWindow);
}

void rlStopTextInput(void)
{
    if (rlIsTextInputActive())
        SDL_StopTextInput(rlPlatformWindowState.GameWindow);

    IsComposing = false;
}

bool rlIsTextInputActive(void)
{
    return rlPlatformWindowState.GameWindow && SDL_TextInputActive(rlPlatformWindowState.GameWindow);
}

void rlSetTextInputArea(RLRectangle2F area, float cursor)
{
    if (!rlPlatformWindowState.GameWindow)
        return;

    SDL_Rect rectangle = { (int)area.X, (int)area.Y, (int)area.Width, (int)area.Height };
    SDL_SetTextInputArea(rlPlatformWindowState.GameWindow, &rectangle, (int)cursor);
}

const char* rlGetTextInput(void)
{
    return Typed.Text ? Typed.Text : "";
}

typedef struct TextField
{
    char* Text;
    size_t Length;
    size_t Size;
    bool IsFull;        // Something was left out, so what comes after it is too
}TextField;

static void AddToField(TextField* field, uint32_t codepoint)
{
    char bytes[5];
    size_t size = rlCodepointToUTF8(codepoint, bytes);

    if (field->IsFull || field->Length + size + 1 > field->Size)
    {
        field->IsFull = true;
        return;
    }

    SDL_memcpy(field->Text + field->Length, bytes, size + 1);
    field->Length += size;
}

static void RemoveLastFromField(TextField* field)
{
    field->IsFull = false;

    // Bytes that start with 10 belong to the character before them
    while (field->Length > 0 && ((uint8_t)field->Text[--field->Length] & 0xC0) == 0x80)
        ;

    field->Text[field->Length] = 0;
}

static void PasteIntoField(TextField* field)
{
    const char* text = rlGetClipboardText();
    uint32_t previous = 0;
    uint32_t codepoint = 0;
    while ((codepoint = rlGetNextCodepoint(&text)) != 0)
    {
        bool isSecondHalfOfBreak = codepoint == '\n' && previous == '\r';
        previous = codepoint;

        if (codepoint == '\n' || codepoint == '\r' || codepoint == '\t')
        {
            if (!isSecondHalfOfBreak)
                AddToField(field, ' ');
        }
        else if (!IsControlCharacter(codepoint))
        {
            AddToField(field, codepoint);
        }
    }
}

bool rlEditText(char* text, uint32_t size)
{
    if (!text || size == 0 || Edits.Size == 0)
        return false;

    TextField field = { text, SDL_strnlen(text, size), size, false };
    if (field.Length == size)
        return false;

    bool changed = false;
    const char* edits = Edits.Text;
    uint32_t codepoint = 0;
    while ((codepoint = rlGetNextCodepoint(&edits)) != 0)
    {
        size_t length = field.Length;

        if (codepoint == EDIT_BACKSPACE)
            RemoveLastFromField(&field);
        else if (codepoint == EDIT_PASTE)
            PasteIntoField(&field);
        else
            AddToField(&field, codepoint);

        changed = changed || field.Length != length;
    }

    return changed;
}

const char* rlGetClipboardText(void)
{
    SDL_free(ClipboardText);
    ClipboardText = SDL_GetClipboardText();
    return ClipboardText ? ClipboardText : "";
}

bool rlSetClipboardText(const char* text)
{
    return SDL_SetClipboardText(text ? text : "");
}
