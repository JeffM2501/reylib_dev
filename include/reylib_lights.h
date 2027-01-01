#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"

// Light for meshes, see reylib_meshes.h. Shapes, textures and text always keep their plain colors.
// Things do not throw shadows.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // How many can shine on the same mesh
#define RL_MAX_LIGHTS 16

    typedef enum RLLightType
    {
        RLLT_DIRECTIONAL_LIGHT = 0,           // Far away, so it comes from the same direction everywhere
        RLLT_POINT_LIGHT,              // Shines in all directions
        RLLT_SPOT_LIGHT               // Shines in a cone
    }RLLightType;

    // rlMakeDirectionalLight, rlMakePointLight and rlMakeSpotLight fill this in. All of it can be changed at any time.
    typedef struct RLLight
    {
        RLLightType Type;
        RLColor Color;          // The alpha is not used
        float Brightness;       // 1 is normal, 0 is off

        RLPoint3F Position;     // Not for the sun
        RLVector3F Direction;   // Where the light goes, not for lamps. Any length except 0.
        float Range;            // Not for the sun. The light gets weaker with the distance, and ends here.
        float Angle;            // Only for spots, how wide the cone is in degrees. The edge is soft.
    }RLLight;

    // With a brightness of 1
    RL_API RLLight rlMakeDirectionalLight(RLVector3F direction, RLColor color);
    RL_API RLLight rlMakePointLight(RLPoint3F position, float range, RLColor color);
    RL_API RLLight rlMakeSpotLight(RLPoint3F position, RLVector3F direction, float range, float angle, RLColor color);

    // Meshes that are drawn after this are lit by these lights. Ambient is the light that is everywhere,
    // so that the dark side is not black, for example { 60, 60, 70, 255 }.
    // The lights are copied. A second rlBeginLights replaces the first, so every mesh can have the ones that are near it.
    // Only RL_MAX_LIGHTS are used, those that are off do not count. Without rlBeginLights, and after rlEndLights, meshes have their plain colors.
    // This also ends with the frame.
    RL_API void rlBeginLights(const RLLight* lights, uint32_t count, RLColor ambient);
    RL_API void rlEndLights(void);

#if defined(__cplusplus)
}
#endif
