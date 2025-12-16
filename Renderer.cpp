#include "Renderer.h"
#include "Shader.h"
#include <iostream>

bool Renderer::init() {
    shader = createShaderProgram();
    if (!shader) return false;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glVertexAttribPointer(2, 3, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), (void*)(4 * sizeof(float)));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return true;
}

void Renderer::cleanup() {
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (ebo) glDeleteBuffers(1, &ebo);
    if (shader) glDeleteProgram(shader);
    vao = vbo = ebo = shader = 0;
    
    layerCache.clear();
}

void Renderer::buildLayerMesh(const Tilemap& world, int zLayer, LayerMesh& mesh) {
    mesh.vertices.clear();
    mesh.indices.clear();
    mesh.vertices.reserve(10000);
    mesh.indices.reserve(30000);

    if (zLayer < 0 || zLayer >= world.getDepth()) return;

    const float tileW_half = 8.0f;
    const float tileH_quarter = 4.0f;
    
    const uint8_t leftShade = 255;
    const uint8_t rightShade = static_cast<uint8_t>(0.65f * 255);

    const int worldWidth = world.getWidth();
    const int worldHeight = world.getHeight();
    const int maxSum = worldWidth + worldHeight - 2;

    auto addQuad = [&](float left, float top, float right, float bottom,
                       float u1, float v1, float u2, float v2,
                       uint8_t shade, int voxelX, int voxelY, int voxelZ) {
        uint32_t baseIdx = static_cast<uint32_t>(mesh.vertices.size());
        
        uint8_t finalR = shade;
        uint8_t finalG = shade;
        uint8_t finalB = shade;
        
        if (selectedX == voxelX && selectedY == voxelY && selectedZ == voxelZ && selectedLayer == zLayer) {
            finalR = 0;
            finalG = 0;
            finalB = 0;
        }
        
        mesh.vertices.push_back({ left, top, u1, v1, finalR, finalG, finalB, 0 });
        mesh.vertices.push_back({ right, top, u2, v1, finalR, finalG, finalB, 0 });
        mesh.vertices.push_back({ right, bottom, u2, v2, finalR, finalG, finalB, 0 });
        mesh.vertices.push_back({ left, bottom, u1, v2, finalR, finalG, finalB, 0 });
        
        mesh.indices.push_back(baseIdx + 0);
        mesh.indices.push_back(baseIdx + 1);
        mesh.indices.push_back(baseIdx + 2);
        mesh.indices.push_back(baseIdx + 0);
        mesh.indices.push_back(baseIdx + 2);
        mesh.indices.push_back(baseIdx + 3);
    };

    for (int sum = 0; sum <= maxSum; sum++) {
        for (int z = 0; z <= zLayer; z++) {
            const float zOffset = (float)z * tileH;
            
            for (int x = 0; x < worldWidth; x++) {
                int y = sum - x;
                if (y < 0 || y >= worldHeight) continue;

                const Voxel& voxel = world.get(x, y, z);
                if (voxel.isAir()) continue;

                const std::string& voxelType = VoxelRegistry::getName(voxel.id);
                if (!atlas.hasVoxel(voxelType)) continue;

                const bool isAtViewingLayer = (z == zLayer);
                const bool hasAirAbove = world.isAir(x, y, z + 1);
                const bool isTopVisible = isAtViewingLayer || hasAirAbove;

                const bool isLeftSideVisible = (x + 1 >= worldWidth) || world.isAir(x + 1, y, z);
                const bool isRightSideVisible = (y + 1 >= worldHeight) || world.isAir(x, y + 1, z);

                if (!isTopVisible && !isLeftSideVisible && !isRightSideVisible) continue;

                const float sx = (float)(x - y) * tileW_half;
                const float sy = (float)(x + y) * tileH_quarter - zOffset;

                const float left = sx - tileW_half;
                const float right = sx + tileW_half;
                const float top = sy;
                const float bottom = sy + spriteH;

                float u1, v1, u2, v2;

                if (isRightSideVisible) {
                    atlas.getTexCoords(voxelType, false, u1, v1, u2, v2);
                    addQuad(left, top, right, bottom, u1, v1, u2, v2, leftShade, x, y, z);
                }

                if (isLeftSideVisible) {
                    atlas.getTexCoords(voxelType, false, u1, v1, u2, v2);
                    addQuad(left, top, right, bottom, u2, v1, u1, v2, rightShade, x, y, z);
                }

                if (isTopVisible) {
                    atlas.getTexCoords(voxelType, true, u1, v1, u2, v2);
                    addQuad(left, top, right, bottom, u1, v1, u2, v2, 255, x, y, z);
                }
            }
        }
    }

    mesh.isBuilt = true;
}

void Renderer::setSelection(int x, int y, int z, int layer) {
    if (selectedX >= 0 && selectedLayer >= 0) {
        worldDirty = true;
    }
    
    selectedX = x;
    selectedY = y;
    selectedZ = z;
    selectedLayer = layer;
    
    std::cout << "Selected voxel at (" << x << ", " << y << ", " << z << ") on layer " << layer << std::endl;
    
    worldDirty = true;
}

void Renderer::clearSelection() {
    if (selectedX >= 0) {
        selectedX = selectedY = selectedZ = selectedLayer = -1;
        worldDirty = true;
    }
}

void Renderer::setLayer(int layer) {
    currentLayer = layer;
}

void Renderer::ensureLayerBuilt(const Tilemap& world, int zLayer) {
    auto it = layerCache.find(zLayer);
    if (it != layerCache.end() && it->second.isBuilt && !worldDirty) {
        return;
    }

    std::cout << "Building mesh for layer " << zLayer << "..." << std::endl;
    
    LayerMesh& mesh = layerCache[zLayer];
    buildLayerMesh(world, zLayer, mesh);
    
    std::cout << "Layer " << zLayer << ": " << mesh.vertices.size() << " vertices, " 
              << mesh.indices.size() << " indices" << std::endl;
    
    worldDirty = false;
}

void Renderer::prebuildAllLayers(const Tilemap& world) {
    std::cout << "\n=== Pre-building all layer meshes ===" << std::endl;
    
    for (int z = 0; z < world.getDepth(); z++) {
        LayerMesh& mesh = layerCache[z];
        buildLayerMesh(world, z, mesh);
        
        std::cout << "Layer " << z << ": " << mesh.vertices.size() << " vertices, " 
                  << mesh.indices.size() << " indices ("
                  << (mesh.vertices.size() * sizeof(Vertex) + mesh.indices.size() * sizeof(uint32_t)) / 1024 
                  << " KB)" << std::endl;
    }
    
    std::cout << "=== All layers pre-built! ===" << std::endl;
    worldDirty = false;
}

void Renderer::draw(int screenW, int screenH, float camX, float camY) {
    auto it = layerCache.find(currentLayer);
    if (it == layerCache.end() || !it->second.isBuilt) return;
    
    const LayerMesh& mesh = it->second;
    if (mesh.indices.empty() || !shader || !texture) return;

    glUseProgram(shader);
    glUniform2f(glGetUniformLocation(shader, "uScreen"), (float)screenW, (float)screenH);
    glUniform2f(glGetUniformLocation(shader, "uCamera"), camX, camY);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(shader, "uTex"), 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex), 
                 mesh.vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(uint32_t), 
                 mesh.indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()), GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
    glDisable(GL_BLEND);
}