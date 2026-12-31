#include "reylib_input_keyboard.h"

#include "platforms/reylib_platform.h"

RLPlaformKeyboardState rlPlatformKeyboardState = { 0 };

void rlSdlProcessKeyEvents(SDL_Event* event)
{
    if ((int)event->key.scancode >= RLPK_MAX)
        return;

    RLKeyboardPhysicalKey key = (RLKeyboardPhysicalKey)event->key.scancode;
    rlPlatformKeyboardState.Down[key] = event->key.down;

    if (event->key.repeat)
    {
        rlPlatformKeyboardState.Repeated[key] = true;
        return;
    }

    if (event->key.down)
        rlPlatformKeyboardState.Pressed[key] = true;
    else
        rlPlatformKeyboardState.Released[key] = true;

    if (rlPlatformKeyboardState.KeyEventMapSize >= MAX_KEY_EVENT_SIZE)
        return;

    RLPlaformKeyboardEvent* keyEvent = &rlPlatformKeyboardState.KeyEventMap[rlPlatformKeyboardState.KeyEventMapSize++];
    keyEvent->Key = key;
    keyEvent->Down = event->key.down;
}

void rlSdlUpdateKeyboardFrame(void)
{
    SDL_zeroa(rlPlatformKeyboardState.Pressed);
    SDL_zeroa(rlPlatformKeyboardState.Released);
    SDL_zeroa(rlPlatformKeyboardState.Repeated);
    rlPlatformKeyboardState.KeyEventMapSize = 0;
}

bool rlIsPhysicalKeyDown(RLKeyboardPhysicalKey key)
{
    return rlPlatformKeyboardState.Down[key];
}

bool rlIsPhysicalKeyUp(RLKeyboardPhysicalKey key)
{
    return !rlPlatformKeyboardState.Down[key];
}

bool rlIsPhysicalKeyPressed(RLKeyboardPhysicalKey key)
{
    return rlPlatformKeyboardState.Pressed[key];
}

bool rlIsPhysicalKeyReleased(RLKeyboardPhysicalKey key)
{
    return rlPlatformKeyboardState.Released[key];
}

bool rlIsLogicalKeyDown(RLKeyboardLogicalKey key)
{
    return rlIsPhysicalKeyDown(rlGetPhysicalKey(key));
}

bool rlIsLogicalKeyUp(RLKeyboardLogicalKey key)
{
    return rlIsPhysicalKeyUp(rlGetPhysicalKey(key));
}

bool rlIsLogicalKeyPressed(RLKeyboardLogicalKey key)
{
    return rlIsPhysicalKeyPressed(rlGetPhysicalKey(key));
}

bool rlIsLogicalKeyReleased(RLKeyboardLogicalKey key)
{
    return rlIsPhysicalKeyReleased(rlGetPhysicalKey(key));
}

bool rlIsPhysicalKeyRepeated(RLKeyboardPhysicalKey key)
{
    return rlPlatformKeyboardState.Repeated[key];
}

bool rlIsLogicalKeyRepeated(RLKeyboardLogicalKey key)
{
    return rlIsPhysicalKeyRepeated(rlGetPhysicalKey(key));
}

uint32_t rlGetKeyDownEventListSize(void)
{
    return rlPlatformKeyboardState.KeyEventMapSize;
}

RLKeyboardPhysicalKey rlGetKeyDownEventListItem(uint32_t index, bool* isDown)
{
    if (index >= rlPlatformKeyboardState.KeyEventMapSize)
    {
        if (isDown)
            *isDown = false;
        return RLPK_UNKNOWN;
    }

    if (isDown)
        *isDown = rlPlatformKeyboardState.KeyEventMap[index].Down;

    return rlPlatformKeyboardState.KeyEventMap[index].Key;
}

RLKeyboardLogicalKey rlGetLogicalKey(RLKeyboardPhysicalKey key)
{
    return (RLKeyboardLogicalKey)SDL_GetKeyFromScancode((SDL_Scancode)key, SDL_KMOD_NONE, false);
}

RLKeyboardPhysicalKey rlGetPhysicalKey(RLKeyboardLogicalKey key)
{
    return (RLKeyboardPhysicalKey)SDL_GetScancodeFromKey((SDL_Keycode)key, NULL);
}

const char* rlGetKeyName(RLKeyboardLogicalKey key)
{
    return SDL_GetKeyName(key);
}

bool rlIsKeyModifierDown(uint16_t modifier)
{
    SDL_Keymod modState = SDL_GetModState();

    if (modifier == RLKey_MOD_NONE)
        return (modState & (RLKey_MOD_SHIFT | RLKey_MOD_CTRL | RLKey_MOD_ALT | RLKey_MOD_GUI)) == 0;

    return (modState & modifier) != 0;
}
