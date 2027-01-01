// mesh_picking.c : Finds the triangle of a mesh that is under the mouse

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - mesh picking", RLWF_RESIZABLE))
        return 1;

    // The data is kept, because the graphics card can not tell what is hit
    RLMeshData data = rlNewMeshDataTorus(1.5f, 0.6f, 16, 32);
    RLMesh ring = rlLoadMeshFromData(data);
    RLMaterial material = RLMaterialDefault;
    material.Color = SKYBLUE;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 5, 7 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_RIGHT))
            rlOrbitCamera3D(&camera, rlGetMouseDelta().X * 0.3f, -rlGetMouseDelta().Y * 0.3f, 1);
        RLMatrix place = rlMatrixCompose((RLPoint3F){ 0, 1.5f, 0 }, rlQuaternionFromEuler((RLVector3F){ 0.6f, (float)rlGetTime() * 0.4f, 0 }), (RLVector3F){ 1, 1, 1 });

        // The ground is also there, and what is nearer counts
        RLRay ray = rlGetScreenToWorldRay(rlGetMousePosition(), &camera);
        RLRayCollision hit = rlGetRayCollisionMesh(ray, data, &place);
        RLRayCollision ground = rlGetRayCollisionPlane(ray, (RLPoint3F){ 0, 0, 0 }, (RLVector3F){ 0, 1, 0 });
        const char* name = hit.Hit ? "the ring" : "nothing";
        if (ground.Hit && (!hit.Hit || ground.Distance < hit.Distance))
        {
            hit = ground;
            name = "the ground";
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawMesh(&ring, &material, &place);
        rlEndLights();
        if (hit.Hit)
        {
            rlDrawSphere(hit.Point, 0.08f, RED);
            rlDrawLine3D(hit.Point, rlVector3FAdd(hit.Point, hit.Normal), 3, RED);
            rlDrawCircleOutline3D(rlVector3FAdd(hit.Point, rlVector3FScale(hit.Normal, 0.02f)), 0.3f, hit.Normal, 2, RED);
        }
        rlEndCamera3D();
        rlDrawText(NULL, exText("The mouse is over %s", name), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyMesh(ring);
    rlDestroyMeshData(data);
    rlShutdown();
    return 0;
}
