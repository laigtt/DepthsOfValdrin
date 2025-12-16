#pragma once
#include <string>
#include <unordered_map>

class Atlas {
private:
    static constexpr float ATLAS_WIDTH = 96.0f;
    static constexpr float ATLAS_HEIGHT = 32.0f;
    static constexpr float TILE_SIZE = 16.0f;

    std::unordered_map<std::string, int> voxelMap;

public:
    void registerVoxel(const std::string& name, int column);
    bool hasVoxel(const std::string& name) const;

    void getTexCoords(const std::string& name, bool isTop,
        float& u1, float& v1, float& u2, float& v2) const;

    static float leftShade() { return 1.0f; }
    static float rightShade() { return 0.65f; }
};