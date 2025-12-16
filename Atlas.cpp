#include "Atlas.h"

void Atlas::registerVoxel(const std::string& name, int column) {
    voxelMap[name] = column;
}

bool Atlas::hasVoxel(const std::string& name) const {
    return voxelMap.find(name) != voxelMap.end();
}

void Atlas::getTexCoords(const std::string& name, bool isTop,
    float& u1, float& v1, float& u2, float& v2) const {
    auto it = voxelMap.find(name);
    if (it == voxelMap.end()) {
        u1 = v1 = u2 = v2 = 0.0f;
        return;
    }

    int col = it->second;
    float row = isTop ? 0.0f : 1.0f;

    u1 = (col * TILE_SIZE) / ATLAS_WIDTH;
    v1 = (row * TILE_SIZE) / ATLAS_HEIGHT;
    u2 = ((col + 1) * TILE_SIZE) / ATLAS_WIDTH;
    v2 = ((row + 1) * TILE_SIZE) / ATLAS_HEIGHT;
}