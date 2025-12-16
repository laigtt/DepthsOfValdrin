#pragma once
#include <glad/glad.h>
#include <vector>
#include <unordered_map>
#include <cstdint>

#include "Tilemap.h"
#include "Atlas.h"

// Compact vertex format
struct Vertex {
    float x, y;
    float u, v;
    uint8_t r, g, b;
    uint8_t _pad;
};

// Per-layer mesh cache
struct LayerMesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    bool isBuilt = false;
};

class Renderer {
private:
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLuint shader = 0, texture = 0;
    Atlas atlas;
    
    std::unordered_map<int, LayerMesh> layerCache;
    int currentLayer = -1;

    float tileW = 16.0f;
    float tileH = 8.0f;
    float spriteH = 16.0f;

    bool worldDirty = false;

    int selectedX = -1;
    int selectedY = -1;
    int selectedZ = -1;
    int selectedLayer = -1;
    
    void buildLayerMesh(const Tilemap& world, int zLayer, LayerMesh& mesh);

public:
    bool init();
    void cleanup();

    void setTexture(GLuint tex) { texture = tex; }
    void setAtlas(const Atlas& a) { atlas = a; }

    void setLayer(int layer);
    void ensureLayerBuilt(const Tilemap& world, int zLayer);
    void draw(int screenW, int screenH, float camX, float camY);
    
    void markWorldDirty() { 
        worldDirty = true;
        layerCache.clear();
    }
    
    void prebuildAllLayers(const Tilemap& world);
    
    // CHANGED: Selection modifies mesh colors directly
    void setSelection(int x, int y, int z, int layer);
    void clearSelection();
};