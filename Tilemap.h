#pragma once
#include <vector>
#include "Types.h"

class Tilemap {
private:
    int width, height, depth;
    std::vector<Voxel> voxels;

    inline int index(int x, int y, int z) const {
        return z * (width * height) + y * width + x;
    }

public:
    Tilemap(int w, int h, int d);

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getDepth() const { return depth; }

    const Voxel& get(int x, int y, int z) const;
    
    void set(int x, int y, int z, VoxelID voxelId);
    void set(int x, int y, int z, const std::string& type);
    
    bool isAir(int x, int y, int z) const;
};