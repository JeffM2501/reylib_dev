#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // A view into a 2d world
    typedef struct RLCamera2D
    {
        RLPoint2F Target;       // The point in the world to look at
        RLPoint2F Offset;       // Where Target appears on the screen, half the window size centers it
        float Rotation;         // Turns the world clockwise around Target, in degrees
        float Zoom;             // 1 is the original size, 2 is twice as large. At 0 nothing is visible.
    }RLCamera2D;

    // A camera that changes nothing
#define RLCamera2DIdentity  CLITERAL(RLCamera2D){ { 0, 0 }, { 0, 0 }, 0, 1 }

    // Everything drawn between these is in world coordinates. The camera also ends with the frame.
    // Cameras do not add up, a second rlBeginCamera2D replaces the first.
    RL_API void rlBeginCamera2D(RLCamera2D camera);
    RL_API void rlEndCamera2D(void);

    RL_API RLPoint2F rlGetWorldToScreen2D(RLPoint2F position, RLCamera2D camera);

    // Returns the target of the camera if its zoom is 0
    RL_API RLPoint2F rlGetScreenToWorld2D(RLPoint2F position, RLCamera2D camera);

    // The matrix that turns world coordinates into screen coordinates
    RL_API RLMatrix rlGetCameraMatrix2D(RLCamera2D camera);

    typedef enum RLCameraProjection
    {
        RLCP_PERSPECTIVE = 0,   // Things look smaller far away
        RLCP_ORTHOGRAPHIC       // Things have the same size at every distance
    }RLCameraProjection;

    // A view into a 3d world. X goes right, Y up, and Z towards the viewer of a camera that looks along -Z.
    // Only Position and Target are needed, everything else has a good value for 0.
    typedef struct RLCamera3D
    {
        RLPoint3F Position;
        RLPoint3F Target;               // The point in the world to look at
        RLVector3F Up;                  // Tilts the camera. 0 is the Y axis.
        float FieldOfView;              // How much is visible from top to bottom: in degrees, 0 is 45. For orthographic cameras in world units, 0 is 10.
        RLCameraProjection Projection;
        float NearPlane;                // Nothing nearer than this is visible, 0 is 0.05
        float FarPlane;                 // Nothing further away than this is visible, 0 is 4000
    }RLCamera3D;

    // Everything drawn between these is in the 3d world, and near things hide what is behind them, in any order.
    // Draw transparent things last, from the furthest to the nearest, or they hide what is drawn after them.
    //
    // 2d drawing also works in here, it is on the plane where Z is 0. As Y goes up in 3d, text and textures are upside down there.
    // The camera also ends with the frame. Cameras do not add up, the last one of any kind replaces the one before.
    RL_API void rlBeginCamera3D(const RLCamera3D* camera);
    RL_API void rlEndCamera3D(void);

    // Moves, turns and scales everything that is drawn between these, for example with rlMatrixCompose.
    // Only works inside of rlBeginCamera3D and ends with it. A second one replaces the first, multiply matrices to combine them.
    RL_API void rlBeginTransform3D(const RLMatrix* transform);
    RL_API void rlEndTransform3D(void);

    // Everything that is drawn later appears in front of what is already there, for example for a weapon in first person.
    // rlClearBackground does this too.
    RL_API void rlClearDepth(void);

    // X and Y are the position in the window. Z is how far it is in front of the camera, if it is not above 0 the position can not be seen.
    RL_API RLVector3F rlGetWorldToScreen3D(RLPoint3F position, const RLCamera3D* camera);

    // Everything that is under a position in the window, for example under the mouse
    RL_API RLRay rlGetScreenToWorldRay(RLPoint2F position, const RLCamera3D* camera);

    // The same for a view with another size than the window, such as a render target
    RL_API RLVector3F rlGetWorldToView3D(RLPoint3F position, const RLCamera3D* camera, RLVector2F viewSize);
    RL_API RLRay rlGetViewToWorldRay(RLPoint2F position, const RLCamera3D* camera, RLVector2F viewSize);

    // The matrix that moves the world in front of the camera, and the one that makes it flat. Aspect is width divided by height.
    RL_API RLMatrix rlGetCameraViewMatrix3D(const RLCamera3D* camera);
    RL_API RLMatrix rlGetCameraProjectionMatrix3D(const RLCamera3D* camera, float aspect);

    // Moves the camera and its target. X is to the right, Y up and Z forward, as the camera sees it.
    // With isLevel forward stays level when the camera looks up or down, for walking. Without it the camera flies.
    RL_API void rlMoveCamera3D(RLCamera3D* camera, RLVector3F distance, bool isLevel);

    // Looks around, in degrees. Positive values look right and up. Stops before it turns over.
    RL_API void rlTurnCamera3D(RLCamera3D* camera, float right, float up);

    // Turns the view in the same way, but moves around the target. The distance to it is multiplied by distanceScale, 1 keeps it.
    RL_API void rlOrbitCamera3D(RLCamera3D* camera, float right, float up, float distanceScale);

#if defined(__cplusplus)
}

static inline void rlBeginCamera3D(const RLCamera3D& camera) { rlBeginCamera3D(&camera); }
static inline void rlBeginTransform3D(const RLMatrix& transform) { rlBeginTransform3D(&transform); }
static inline RLVector3F rlGetWorldToScreen3D(RLPoint3F position, const RLCamera3D& camera) { return rlGetWorldToScreen3D(position, &camera); }
static inline RLRay rlGetScreenToWorldRay(RLPoint2F position, const RLCamera3D& camera) { return rlGetScreenToWorldRay(position, &camera); }
static inline RLVector3F rlGetWorldToView3D(RLPoint3F position, const RLCamera3D& camera, RLVector2F viewSize) { return rlGetWorldToView3D(position, &camera, viewSize); }
static inline RLRay rlGetViewToWorldRay(RLPoint2F position, const RLCamera3D& camera, RLVector2F viewSize) { return rlGetViewToWorldRay(position, &camera, viewSize); }
static inline RLMatrix rlGetCameraViewMatrix3D(const RLCamera3D& camera) { return rlGetCameraViewMatrix3D(&camera); }
static inline RLMatrix rlGetCameraProjectionMatrix3D(const RLCamera3D& camera, float aspect) { return rlGetCameraProjectionMatrix3D(&camera, aspect); }
static inline void rlMoveCamera3D(RLCamera3D& camera, RLVector3F distance, bool isLevel) { rlMoveCamera3D(&camera, distance, isLevel); }
static inline void rlTurnCamera3D(RLCamera3D& camera, float right, float up) { rlTurnCamera3D(&camera, right, up); }
static inline void rlOrbitCamera3D(RLCamera3D& camera, float right, float up, float distanceScale) { rlOrbitCamera3D(&camera, right, up, distanceScale); }
#endif
