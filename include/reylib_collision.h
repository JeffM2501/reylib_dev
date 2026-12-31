#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

// 2d collision checks. Rectangles must not have a negative size.
// Shapes that only touch do not collide, so tiles next to each other do not either.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    RL_API bool rlCheckCollisionRectangles(RLRectangle2F a, RLRectangle2F b);

    // The area where both rectangles overlap, all 0 if they do not
    RL_API RLRectangle2F rlGetCollisionRectangle(RLRectangle2F a, RLRectangle2F b);

    RL_API bool rlCheckCollisionCircles(RLPoint2F centerA, float radiusA, RLPoint2F centerB, float radiusB);
    RL_API bool rlCheckCollisionCircleRectangle(RLPoint2F center, float radius, RLRectangle2F rectangle);
    RL_API bool rlCheckCollisionCircleLine(RLPoint2F center, float radius, RLPoint2F start, RLPoint2F end);

    // Lines that touch or lie on top of each other do collide.
    // If they do and collisionPoint is not NULL, it is set to a point that is on both.
    RL_API bool rlCheckCollisionLines(RLPoint2F startA, RLPoint2F endA, RLPoint2F startB, RLPoint2F endB, RLPoint2F* collisionPoint);

    // The left and top edges are part of the rectangle, the right and bottom ones are not.
    // So a point is never in two tiles at once.
    RL_API bool rlCheckCollisionPointRectangle(RLPoint2F point, RLRectangle2F rectangle);
    RL_API bool rlCheckCollisionPointCircle(RLPoint2F point, RLPoint2F center, float radius);

    // The edges are part of the triangle
    RL_API bool rlCheckCollisionPointTriangle(RLPoint2F point, RLPoint2F a, RLPoint2F b, RLPoint2F c);

    // True if the point is no further than maxDistance from the line
    RL_API bool rlCheckCollisionPointLine(RLPoint2F point, RLPoint2F start, RLPoint2F end, float maxDistance);

    // The polygon can have any shape, including dents
    RL_API bool rlCheckCollisionPointPolygon(RLPoint2F point, const RLPoint2F* points, uint32_t pointCount);

#if defined(__cplusplus)
}
#endif
