#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"
#include "reylib_textures.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    /// <summary>
    /// Clear the current render target with a color
    /// </summary>
    /// <param name="color">The color to clear</param>
    RL_API void rlClearBackground(RLColor color);

    /// <summary>
    /// Draw a filled colored rectangle
    /// </summary>
    /// <param name="rectangle">The bounding rectangle to draws</param>
    /// <param name="color">The fill color</param>
    RL_API void rlDrawRectangle(RLRectangle2F rectangle, RLColor color);

    /// <summary>
    /// Draw a solid rectangle relative to a specific point. The rectangle X,Y origin will be added to the provided point
    /// </summary>
    /// <param name="rectangle">The relative rectangle to draw </param>
    /// <param name="point">The point to draw the rectangle at</param>
    /// <param name="color">The fill color</param>
    RL_API void rlDrawRectangleAtPosition(RLRectangle2F rectangle, RLPoint2F point, RLColor color);

    /// <summary>
    /// Draw an entire texture to a destination rectangle in the render target
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="destRect">The destination rect to fit the texture too</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTexture(RLTexture texture, RLRectangle2F destRect, RLColor tint);

    /// <summary>
    /// Draws part of a texture to a destination rectangle in the render target
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from</param>
    /// <param name="destRect">The destination rect to fit the texture too</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureRect(RLTexture texture, RLRectangle2F sourceRect, RLRectangle2F destRect, RLColor tint);

    /// <summary>
    /// Draws an entire texture at a location in the render target at its original size
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="point">The locationt to draw the texture at (upper left as origin)</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureAtPosition(RLTexture texture, RLPoint2F point, RLColor tint);

    /// <summary>
    /// Draws part of a texture at a location in the render target at its original size
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from</param>
    /// <param name="point">The locationt to draw the texture at (upper left as origin)</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureRectAtPosition(RLTexture texture, RLRectangle2F sourceRect, RLPoint2F point, RLColor tint);

    /// <summary>
    ///  Draws an entire texture at a location, rotation, and scale in the render target
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="transform">The location of the upper left corner before rotation, clockwise rotation in degrees, and scale. A negative scale flips the texture in place</param>
    /// <param name="center">The point to rotate around, relative to the upper left corner (at destination scale). It does not move the texture</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureAtTransform(RLTexture texture, RLTransform2D transform, RLPoint2F center, RLColor tint);

    /// <summary>
    /// Draws part of a texture to a destination rectangle in the render target at a location, rotation, and scale in the render target
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from</param>
    /// <param name="transform">The location of the upper left corner before rotation, clockwise rotation in degrees, and scale. A negative scale flips the texture in place</param>
    /// <param name="center">The point to rotate around, relative to the upper left corner (at destination scale). It does not move the texture</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureRectAtTransform(RLTexture texture, RLRectangle2F sourceRect, RLTransform2D transform, RLPoint2F center, RLColor tint);

    // The parts along the edges of a texture that keep their size, in pixels
    typedef struct RLBorder
    {
        float Left, Top, Right, Bottom;
    }RLBorder;

    /// <summary>
    /// Draws a panel or button of any size. The corners keep their size, the edges are stretched along the side and the middle fills the rest.
    /// With a border of 0 at the top and bottom, or left and right, it is stretched in three parts in one direction
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from</param>
    /// <param name="border">The size of the edges. They are made smaller if the destination has no room for them</param>
    /// <param name="destRect">The destination rect to fill</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawTextureNinePatch(RLTexture texture, RLRectangle2F sourceRect, RLBorder border, RLRectangle2F destRect, RLColor tint);

    // A corner of a triangle for rlDrawTriangles
    typedef struct RLVertex2D
    {
        RLPoint2F Position;
        RLVector2F TexCoord;        // 0, 0 is the upper left corner of the texture and 1, 1 the lower right one
        RLColor Color;
    }RLVertex2D;

    /// <summary>
    /// Draws any number of triangles in one call, for user interfaces, particles, bent textures and other shapes of your own
    /// </summary>
    /// <param name="texture">Texture to draw, or NULL for plain colors</param>
    /// <param name="vertices">The corners. The color of each tints the texture, and blends into those of the other corners</param>
    /// <param name="vertexCount">The number of vertices</param>
    /// <param name="indices">Three for each triangle, in any order. They are positions in the vertices, nothing is drawn if one is too large</param>
    /// <param name="indexCount">The number of indices, not of triangles</param>
    RL_API void rlDrawTriangles(const RLTexture* texture, const RLVertex2D* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount);

    // Billboards are textures in the 3d world that turn to the camera, for trees, characters, smoke and labels.
    // They only draw between rlBeginCamera3D and rlEndCamera3D. What is fully transparent does not hide anything,
    // but where the texture is only partly transparent, billboards have to be drawn from the furthest to the nearest.

    /// <summary>
    /// Draws an entire texture that always faces the camera. The width follows from the shape of the texture
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="center">The place of the middle of the texture in the world</param>
    /// <param name="height">The height in the world</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawBillboard(RLTexture texture, RLPoint3F center, float height, RLColor tint);

    /// <summary>
    /// Draws part of a texture that always faces the camera
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from. A negative width or height flips it</param>
    /// <param name="center">The place of the middle of the texture in the world</param>
    /// <param name="size">The size in the world</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawBillboardRect(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F center, RLVector2F size, RLColor tint);

    /// <summary>
    /// Draws part of a texture that can stay upright and rotate
    /// </summary>
    /// <param name="texture">Texture to draw</param>
    /// <param name="sourceRect">The local source rect that defines the part of the texture to draw from. A negative width or height flips it</param>
    /// <param name="position">The place of the pivot in the world</param>
    /// <param name="size">The size in the world</param>
    /// <param name="up">The direction of the upper edge. With the Y axis it stays upright like a tree, even if the camera looks down. 0 always faces the camera</param>
    /// <param name="pivot">The point of the texture that is at the position. 0, 0 is the upper left corner, 1, 1 the lower right one, and 0.5, 1 the middle of the lower edge</param>
    /// <param name="rotation">Clockwise rotation around the pivot in degrees</param>
    /// <param name="tint">A color to tint the texture with</param>
    RL_API void rlDrawBillboardRotated(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F position, RLVector2F size, RLVector3F up, RLVector2F pivot, float rotation, RLColor tint);

#if defined(__cplusplus)
}
#endif
