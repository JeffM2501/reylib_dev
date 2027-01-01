// model_loading.c : Loads a model from a file

#include "examples.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#define REYLIB_IO_MODEL_IMPLEMENTATION
#include "reylib_io_model.h"

// So that there is something to load
static bool WriteHouse(const char* objPath, const char* mtlName)
{
    FILE* file = fopen(mtlName, "w");
    if (!file)
        return false;
    fprintf(file, "newmtl walls\nKd 0.9 0.8 0.6\nnewmtl roof\nKd 0.8 0.2 0.2\nnewmtl door\nKd 0.4 0.25 0.15\n");
    fclose(file);

    file = fopen(objPath, "w");
    if (!file)
        return false;
    fprintf(file, "mtllib %s\n", mtlName);
    // v is a corner, and f a side that uses the corners by their number
    fprintf(file, "v -1 0 1\nv 1 0 1\nv 1 1.2 1\nv -1 1.2 1\nv -1 0 -1\nv 1 0 -1\nv 1 1.2 -1\nv -1 1.2 -1\nv 0 2.1 1\nv 0 2.1 -1\n");
    fprintf(file, "v -0.25 0 1.01\nv 0.25 0 1.01\nv 0.25 0.8 1.01\nv -0.25 0.8 1.01\nv 1.2 1.05 1.2\nv 0 2.15 1.2\nv -1.2 1.05 1.2\nv 1.2 1.05 -1.2\nv 0 2.15 -1.2\nv -1.2 1.05 -1.2\n");
    fprintf(file, "usemtl walls\nf 1 2 3 9 4\nf 6 5 8 10 7\nf 2 6 7 3\nf 5 1 4 8\n");
    fprintf(file, "usemtl roof\nf 15 18 19 16\nf 16 19 20 17\nf 18 15 16 19\nf 19 16 17 20\n");
    fprintf(file, "usemtl door\nf 11 12 13 14\n");
    fclose(file);
    return true;
}

int main(int argc, char** argv)
{
    if (!rlInitAppSimple(960, 540, "reylib models - model loading", RLWF_RESIZABLE))
        return 1;

    // Start the program with the path of a GLB, GLTF or OBJ file to see that one
    const char* path = argc > 1 ? argv[1] : "example_house.obj";
    if (argc <= 1)
        WriteHouse(path, "example_house.mtl");
    RLModel model = rlLoadModel(path);

    // So that it fits into the view
    RLVector3F size = rlVector3FSubtract(model.Bounds.Max, model.Bounds.Min);
    float largest = fmaxf(fmaxf(size.X, size.Y), fmaxf(size.Z, 0.001f));
    RLCamera3D camera = { 0 };
    camera.Target = rlVector3FLerp(model.Bounds.Min, model.Bounds.Max, 0.5f);
    camera.Position = rlVector3FAdd(camera.Target, rlVector3FScale((RLVector3F){ 1, 0.8f, 1.6f }, largest));
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);
    bool showBounds = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, largest / 4, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 120, 120, 130, 255 });
        rlDrawModel(&model, NULL, WHITE);
        rlEndLights();
        if (showBounds)
            rlDrawBoundingBox(model.Bounds, 2, LIME);
        rlEndCamera3D();
        rlDrawText(NULL, model.Parts ? exText("%s: %u meshes, %u materials", path, model.MeshCount, model.MaterialCount) : "The file could not be loaded", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        showBounds = exCheckBox((RLPoint2F){ 20, 50 }, "Show the box around it", showBounds);

        rlEndFrame();
    }

    rlDestroyModel(&model);
    rlShutdown();
    return 0;
}
