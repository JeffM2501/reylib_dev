#include "reylib_mesh_lists.h"
#include "reylib_gpu.h"
#include "reylib_math.h"

// The functions for models are in reylib_models.c, as they share their code with those that draw right away

RLMeshList rlNewMeshList(void)
{
    return (RLMeshList){ rlGpuCreateMeshList() };
}

void rlDestroyMeshList(RLMeshList list)
{
    rlGpuDestroyMeshList((RLGpuMeshList*)list.List);
}

void rlClearMeshList(RLMeshList list)
{
    if (list.List)
        rlGpuClearMeshList((RLGpuMeshList*)list.List);
}

void rlAddMesh(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform)
{
    const RLMatrix identity = RLMatrixIdentity;
    rlAddMeshInstanced(list, mesh, material, transform ? transform : &identity, 1);
}

void rlAddMeshInstanced(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count)
{
    const RLMaterial plain = RLMaterialDefault;
    if (list.List && mesh->Mesh && transforms)
        rlGpuAddToMeshList((RLGpuMeshList*)list.List, (const RLGpuMesh*)mesh->Mesh, material ? material : &plain, transforms, count, NULL);
}

void rlDrawMeshList(RLMeshList list)
{
    if (list.List)
        rlGpuDrawMeshList((const RLGpuMeshList*)list.List);
}
