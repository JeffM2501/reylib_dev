// first_person_maze.c : Find the way through a maze, from the inside

#include "examples.h"
#include "maze.h"

#define SIZE 15

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - first person maze", RLWF_RESIZABLE))
        return 1;

    RLImage map = MakeMaze(SIZE);
    RLTexture mapTexture = rlLoadTextureFromImage(map);
    mapTexture.Filter = RLTF_NEAREST;
    RLMesh maze = MakeMazeMesh(map);
    RLMaterial material = RLMaterialDefault;
    material.Texture = MakeMazeTexture();
    const RLPoint3F goal = { SIZE - 1.5f, 0.5f, SIZE - 1.5f };

    // It begins with a view into the open direction
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 1.5f, 0.5f, 1.5f };
    camera.Target = IsWall(map, 2, 1) ? (RLPoint3F){ 1.5f, 0.5f, 2.5f } : (RLPoint3F){ 2.5f, 0.5f, 1.5f };
    camera.FieldOfView = 60;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlTurnCamera3D(&camera, (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 120 * rlGetFrameTime(), 0);
        float distance = 2 * rlGetFrameTime();
        RLPoint3F before = camera.Position;
        rlMoveCamera3D(&camera, (RLVector3F){ (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * distance, 0, (rlIsPhysicalKeyDown(RLPK_W) || rlIsPhysicalKeyDown(RLPK_UP)) * distance - (rlIsPhysicalKeyDown(RLPK_S) || rlIsPhysicalKeyDown(RLPK_DOWN)) * distance }, true);

        // Each direction is checked on its own, so that it slides along the walls
        for (int axis = 0; axis < 2; axis++)
        {
            RLPoint2F here = axis == 0 ? (RLPoint2F){ camera.Position.X, before.Z } : (RLPoint2F){ camera.Position.X, camera.Position.Z };
            bool isBlocked = false;
            for (int y = (int)here.Y - 1; y <= (int)here.Y + 1; y++)
                for (int x = (int)here.X - 1; x <= (int)here.X + 1; x++)
                    isBlocked = isBlocked || (IsWall(map, x, y) && rlCheckCollisionCircleRectangle(here, 0.2f, (RLRectangle2F){ (float)x, (float)y, 1, 1 }));
            if (isBlocked && axis == 0)
            {
                camera.Target.X += before.X - camera.Position.X;
                camera.Position.X = before.X;
            }
            else if (isBlocked)
            {
                camera.Target.Z += before.Z - camera.Position.Z;
                camera.Position.Z = before.Z;
            }
        }
        bool isDone = rlVector3FDistance(camera.Position, goal) < 0.7f;

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        const RLLight lamp = rlMakePointLight(camera.Position, 7, (RLColor){ 255, 230, 190, 255 });
        rlBeginLights(&lamp, 1, (RLColor){ 70, 70, 90, 255 });
        rlDrawMesh(&maze, &material, NULL);
        rlEndLights();
        rlDrawSphere((RLPoint3F){ goal.X, 0.4f + sinf((float)rlGetTime() * 3) * 0.1f, goal.Z }, 0.15f, GOLD);
        rlEndCamera3D();

        // The map, with the place and the direction of the player
        rlDrawTexture(mapTexture, (RLRectangle2F){ 20, 60, SIZE * 8, SIZE * 8 }, rlColorAlpha(WHITE, 0.8f));
        RLPoint2F dot = (RLPoint2F){ 20 + camera.Position.X * 8, 60 + camera.Position.Z * 8 };
        rlDrawCircle(dot, 4, RED);
        rlDrawLine(dot, (RLPoint2F){ dot.X + (camera.Target.X - camera.Position.X) * 12, dot.Y + (camera.Target.Z - camera.Position.Z) * 12 }, 2, RED);
        rlDrawCircle((RLPoint2F){ 20 + goal.X * 8, 60 + goal.Z * 8 }, 4, GOLD);
        rlDrawText(NULL, isDone ? "You found it!" : "Arrow keys and WASD: find the golden ball", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyImage(map);
    rlDestroyTexture(mapTexture);
    rlDestroyTexture(material.Texture);
    rlDestroyMesh(maze);
    rlShutdown();
    return 0;
}
