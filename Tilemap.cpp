#include "Tilemap.h"

Tilemap::Tilemap(int w, int h, int d)
    : width(w), height(h), depth(d),
      voxels(static_cast<size_t>(w) * h * d) {
}

const Voxel& Tilemap::get(int x, int y, int z) const {
    return voxels[index(x, y, z)];
}

void Tilemap::set(int x, int y, int z, VoxelID voxelId) {
    voxels[index(x, y, z)].id = voxelId;
}

void Tilemap::set(int x, int y, int z, const std::string& type) {
    set(x, y, z, VoxelRegistry::getID(type));
}

bool Tilemap::isAir(int x, int y, int z) const {
    if (x < 0 || y < 0 || z < 0 ||
        x >= width || y >= height || z >= depth) {
        return true;
    }
    return get(x, y, z).isAir();
}