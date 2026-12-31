#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"

// 3d shapes. They only draw between rlBeginCamera3D and rlEndCamera3D, see reylib_camera.h.
//
//  - The thickness of lines and the size of points are the same at every distance, in window coordinates.
//    For lines with a real thickness in the world use a cylinder.
//  - Closed shapes can not be seen from the inside. Triangles, circles and planes are visible from both sides.
//  - Filled curves get as many segments as they need for their size on the screen. Outlines have the number that is given.
//  - There is no light, so every side of a shape has the same color. Outlines make them easier to see.
//  - To turn a shape use rlBeginTransform3D.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Lines

    RL_API void rlDrawLine3D(RLPoint3F start, RLPoint3F end, float thickness, RLColor color);

    // A square that always faces the camera
    RL_API void rlDrawPoint3D(RLPoint3F position, float size, RLColor color);

    // As far as the camera can see
    RL_API void rlDrawRay(RLRay ray, float thickness, RLColor color);

    // Squares on the ground around the origin, where Y is 0. Squares is their number along each side.
    RL_API void rlDrawGrid(uint32_t squares, float squareSize, RLColor color);

    // Flat shapes

    RL_API void rlDrawTriangle3D(RLPoint3F a, RLPoint3F b, RLPoint3F c, RLColor color);

    // Every triangle uses the last two points of the one before
    RL_API void rlDrawTriangleStrip3D(const RLPoint3F* points, uint32_t pointCount, RLColor color);

    // The normal points away from the flat side, use the Y axis for a circle on the ground
    RL_API void rlDrawCircle3D(RLPoint3F center, float radius, RLVector3F normal, RLColor color);
    RL_API void rlDrawCircleOutline3D(RLPoint3F center, float radius, RLVector3F normal, float thickness, RLColor color);

    // Level like the ground. The size is along X and Z.
    RL_API void rlDrawPlane(RLPoint3F center, RLVector2F size, RLColor color);

    // Closed shapes

    // The size is the whole length of each side
    RL_API void rlDrawCube(RLPoint3F center, RLVector3F size, RLColor color);
    RL_API void rlDrawCubeOutline(RLPoint3F center, RLVector3F size, float thickness, RLColor color);

    RL_API void rlDrawBoundingBox(RLBoundingBox box, float thickness, RLColor color);

    RL_API void rlDrawSphere(RLPoint3F center, float radius, RLColor color);

    // Rings are the rows from the top to the bottom, slices go around. The top points along the Y axis.
    RL_API void rlDrawSphereOutline(RLPoint3F center, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color);

    // Start and end are the middle of its flat sides. With a radius of 0 at one end it is a cone.
    RL_API void rlDrawCylinder(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, RLColor color);
    RL_API void rlDrawCylinderOutline(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, uint32_t slices, float thickness, RLColor color);

    // A cylinder with round ends. Start and end are the middle of the half spheres, rings is the number of rows of each.
    RL_API void rlDrawCapsule(RLPoint3F start, RLPoint3F end, float radius, RLColor color);
    RL_API void rlDrawCapsuleOutline(RLPoint3F start, RLPoint3F end, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color);

#if defined(__cplusplus)
}
#endif
