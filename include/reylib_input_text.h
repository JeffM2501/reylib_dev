#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Typed text, which is not the same as pressed keys: it follows the keyboard layout, Shift, dead keys
    // and input methods for languages like Chinese and Japanese. All text is UTF-8.
    // It is off until it is started, and on a phone it shows the on-screen keyboard.
    // Keys still count as pressed while text is typed, use rlIsTextInputActive to ignore the ones that control the game.
    RL_API void rlStartTextInput(void);
    RL_API void rlStopTextInput(void);
    RL_API bool rlIsTextInputActive(void);

    // Where the text is, in window coordinates. Input methods show their suggestions next to it.
    // cursor is the distance from the left side of the area to the text cursor.
    RL_API void rlSetTextInputArea(RLRectangle2F area, float cursor);

    // The text that was typed since the last frame, empty if there was none. It is valid until the end of the frame.
    // Read the characters with rlGetNextCodepoint.
    RL_API const char* rlGetTextInput(void);

    // A simple text field on one line. Applies what was typed this frame to the end of the text, with Backspace and paste.
    // size is the size of the whole buffer, which has to hold text that ends with a 0. What does not fit is left out.
    // Line breaks in pasted text become spaces. Returns true if the text changed.
    RL_API bool rlEditText(char* text, uint32_t size);

    // The text is valid until the next call, and empty if there is no text on the clipboard. Needs a running app.
    RL_API const char* rlGetClipboardText(void);
    RL_API bool rlSetClipboardText(const char* text);

#if defined(__cplusplus)
}
#endif
