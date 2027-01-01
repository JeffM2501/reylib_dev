// maze_from_image.c : A small image becomes a maze in 3d

#include "examples.h"
#include "maze.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - maze from image", RLWF_RESIZABLE))
        return 1;

    RLImage map = MakeMaze(21);
    RLTexture mapTexture = rlLoadTextureFromImage(map);
    mapTexture.Filter = RLTF_NEAREST;
    RLMesh maze = MakeMazeMesh(map);
    RLMaterial material = RLMaterialDefault;
    material.Texture = MakeMazeTexture();

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 10.5f, 18, 29 };
    camera.Target = (RLPoint3F){ 10.5f, 0, 10.5f };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.3f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            rlDestroyImage(map);
            rlDestroyMesh(maze);
            map = MakeMaze(21);
            maze = MakeMazeMesh(map);
            rlUpdateTexture(mapTexture, map);
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 100, 100, 120, 255 });
        rlDrawMesh(&maze, &material, NULL);
        rlEndCamera3D();

        rlDrawTexture(mapTexture, (RLRectangle2F){ 20, 60, 126, 126 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 20, 60, 126, 126 }, 2, DARKGRAY);
        rlDrawText(NULL, "Space makes a new one", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyImage(map);
    rlDestroyTexture(mapTexture);
    rlDestroyTexture(material.Texture);
    rlDestroyMesh(maze);
    rlShutdown();
    return 0;
}
