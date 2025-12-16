#pragma once
#include <string>
#include <cstdint>
#include <unordered_map>
#include <vector>

using VoxelID = uint8_t;

struct Voxel {
    VoxelID id = 0;  // 0 = air, 1+ = actual voxel types
    
    bool isAir() const { return id == 0; }
};

class VoxelRegistry {
private:
    static inline std::vector<std::string> idToName = {"air"};
    static inline std::unordered_map<std::string, VoxelID> nameToId = {{"air", 0}};
    
public:
    static VoxelID registerType(const std::string& name) {
        auto it = nameToId.find(name);
        if (it != nameToId.end()) return it->second;
        
        VoxelID id = static_cast<VoxelID>(idToName.size());
        idToName.push_back(name);
        nameToId[name] = id;
        return id;
    }
    
    static const std::string& getName(VoxelID id) {
        return idToName[id];
    }
    
    static VoxelID getID(const std::string& name) {
        auto it = nameToId.find(name);
        return (it != nameToId.end()) ? it->second : 0;
    }
};