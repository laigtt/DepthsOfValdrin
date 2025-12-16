#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>

#include "Renderer.h"
#include "Texture.h"
#include "Tilemap.h"
#include "Atlas.h"

void errorCallback(int error, const char* desc) {
    std::cerr << "GLFW Error " << error << ": " << desc << std::endl;
}

float noise(float x, float y) {
    int n = (int)x + (int)y * 57;
    n = (n << 13) ^ n;
    return (1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f);
}

float smoothNoise(float x, float y) {
    float fractX = x - (int)x;
    float fractY = y - (int)y;

    int x1 = (int)x;
    int y1 = (int)y;
    int x2 = x1 + 1;
    int y2 = y1 + 1;

    float value1 = noise((float)x1, (float)y1);
    float value2 = noise((float)x2, (float)y1);
    float value3 = noise((float)x1, (float)y2);
    float value4 = noise((float)x2, (float)y2);

    float i1 = value1 * (1 - fractX) + value2 * fractX;
    float i2 = value3 * (1 - fractX) + value4 * fractX;

    return i1 * (1 - fractY) + i2 * fractY;
}

float getHeight(float x, float y, int worldWidth, int worldHeight) {
    float nx = x / (float)worldWidth;
    float ny = y / (float)worldHeight;

    float dx = nx - 0.5f;
    float dy = ny - 0.5f;
    float distFromCenter = std::sqrt(dx * dx + dy * dy) * 2.0f;
    
    float mountainShape = std::pow(std::max(0.0f, 1.0f - distFromCenter), 2.0f);

    float height = 0.0f;
    float amplitude = 1.0f;
    float frequency = 1.0f;

    for (int i = 0; i < 5; i++) {
        height += smoothNoise(nx * frequency * 6, ny * frequency * 6) * amplitude;
        amplitude *= 0.5f;
        frequency *= 2.0f;
    }

    height = height * 0.5f + 0.5f;
    height = mountainShape * (0.8f + height * 0.2f);
    
    return height;
}

struct InputState {
    int layer;
};

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    InputState* state = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (!state) return;
    
    if (yoffset > 0) {
        state->layer++;
    } else if (yoffset < 0) {
        state->layer--;
    }
}

bool screenToVoxel(float screenX, float screenY, float camX, float camY,
                   int currentLayer, const Tilemap& world, int& outX, int& outY, int& outZ) {
    const float tileW = 16.0f;
    const float tileH = 8.0f;
    const float spriteH = 16.0f;
    
    float worldMouseX = screenX - camX;
    float worldMouseY = screenY - camY;
    
    float closestDist = 999999.0f;
    bool found = false;
    
    for (int z = currentLayer; z >= 0; z--) {
        for (int x = 0; x < world.getWidth(); x++) {
            for (int y = 0; y < world.getHeight(); y++) {
                const Voxel& voxel = world.get(x, y, z);
                if (voxel.isAir()) continue;
                
                float voxelWorldX = (x - y) * (tileW / 2.0f);
                float voxelWorldY = (x + y) * (tileH / 2.0f) - z * tileH;
                
                float left = voxelWorldX - tileW / 2.0f;
                float right = voxelWorldX + tileW / 2.0f;
                float top = voxelWorldY;
                float bottom = voxelWorldY + spriteH;
                
                if (worldMouseX >= left && worldMouseX <= right &&
                    worldMouseY >= top && worldMouseY <= bottom) {
                    
                    float voxelCenterX = voxelWorldX;
                    float voxelCenterY = voxelWorldY + spriteH / 2.0f;
                    float dx = worldMouseX - voxelCenterX;
                    float dy = worldMouseY - voxelCenterY;
                    float dist = dx * dx + dy * dy;
                    
                    if (dist < closestDist) {
                        closestDist = dist;
                        outX = x;
                        outY = y;
                        outZ = z;
                        found = true;
                    }
                }
            }
        }
    }
    
    if (found) {
        for (int checkZ = currentLayer; checkZ > outZ; checkZ--) {
            if (!world.isAir(outX, outY, checkZ)) {
                outZ = checkZ;
                break;
            }
        }
    }
    
    return found;
}

int main() {
    glfwSetErrorCallback(errorCallback);

    if (!glfwInit()) {
        std::cerr << "GLFW init failed" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Depths of Valdrin", nullptr, nullptr);
    if (!window) {
        std::cerr << "Window creation failed" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed" << std::endl;
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL " << glGetString(GL_VERSION) << std::endl;

    GLuint tex = loadTexture("assets/atlas.png");
    if (!tex) {
        std::cerr << "Failed to load atlas texture" << std::endl;
        glfwTerminate();
        return -1;
    }

    VoxelRegistry::registerType("air");
    VoxelRegistry::registerType("bedrock");
    VoxelRegistry::registerType("stone");
    VoxelRegistry::registerType("dirt");
    VoxelRegistry::registerType("grass");
    VoxelRegistry::registerType("snow");
    VoxelRegistry::registerType("sand");

    Atlas atlas;
    atlas.registerVoxel("bedrock", 0);
    atlas.registerVoxel("stone", 1);
    atlas.registerVoxel("dirt", 2);
    atlas.registerVoxel("grass", 3);
    atlas.registerVoxel("snow", 4);
    atlas.registerVoxel("sand", 5);

    const int WORLD_WIDTH = 256;
    const int WORLD_HEIGHT = 256;
    const int WORLD_DEPTH = 20;

    Tilemap world(WORLD_WIDTH, WORLD_HEIGHT, WORLD_DEPTH);

    std::cout << "Generating terrain..." << std::endl;
    
    const int SAND_LINE = 3;
    const int SNOW_LINE = 14;
    
    for (int x = 0; x < WORLD_WIDTH; x++) {
        for (int y = 0; y < WORLD_HEIGHT; y++) {
            float heightNormalized = getHeight((float)x, (float)y, WORLD_WIDTH, WORLD_HEIGHT);
            int maxZ = 1 + (int)(heightNormalized * (WORLD_DEPTH - 2));

            for (int z = 0; z <= maxZ; z++) {
                if (z == 0) {
                    world.set(x, y, z, "bedrock");
                }
                else if (z == maxZ) {
                    if (maxZ <= SAND_LINE) {
                        world.set(x, y, z, "sand");
                    }
                    else if (maxZ >= SNOW_LINE) {
                        world.set(x, y, z, "snow");
                    }
                    else {
                        world.set(x, y, z, "grass");
                    }
                }
                else if (z >= maxZ - 3) {
                    world.set(x, y, z, "dirt");
                }
                else {
                    world.set(x, y, z, "stone");
                }
            }
        }
    }

    std::cout << "Terrain generated!" << std::endl;

    Renderer renderer;
    if (!renderer.init()) {
        std::cerr << "Renderer init failed" << std::endl;
        glfwTerminate();
        return -1;
    }

    renderer.setTexture(tex);
    renderer.setAtlas(atlas);
    renderer.prebuildAllLayers(world);

    InputState inputState;
    inputState.layer = WORLD_DEPTH - 1;
    
    float camX = 400.0f;
    float camY = 300.0f;
    
    renderer.setLayer(inputState.layer);
    
    glfwSetWindowUserPointer(window, &inputState);
    glfwSetScrollCallback(window, scrollCallback);

    double lastTime = glfwGetTime();
    int frameCount = 0;
    double fpsUpdateTime = lastTime;

    std::cout << "\n=== CONTROLS ===" << std::endl;
    std::cout << "WASD - Move camera" << std::endl;
    std::cout << "MOUSE WHEEL - Change layer" << std::endl;
    std::cout << "LEFT CLICK - Inspect voxel" << std::endl;
    std::cout << "ESC - Quit" << std::endl;

    int previousLayer = inputState.layer;
    bool mouseWasPressed = false;

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        frameCount++;

        if (currentTime - fpsUpdateTime >= 0.5) {
            double fps = frameCount / (currentTime - fpsUpdateTime);
            std::string title = "Depths of Valdrin | FPS: " + std::to_string((int)fps) + 
                                " | Layer: " + std::to_string(inputState.layer) + 
                                " | " + std::to_string(WORLD_WIDTH) + "x" + std::to_string(WORLD_HEIGHT);
            glfwSetWindowTitle(window, title.c_str());
            
            frameCount = 0;
            fpsUpdateTime = currentTime;
        }

        if (glfwGetKey(window, GLFW_KEY_ESCAPE)) break;
        
        float moveSpeed = 5.0f;
        if (glfwGetKey(window, GLFW_KEY_W)) camY += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_S)) camY -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_A)) camX += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_D)) camX -= moveSpeed;
        
        bool mousePressed = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
        
        if (mousePressed && !mouseWasPressed) {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            
            int voxelX, voxelY, voxelZ;
            if (screenToVoxel((float)mouseX, (float)mouseY, camX, camY,
                              inputState.layer, world, voxelX, voxelY, voxelZ)) {
                const Voxel& voxel = world.get(voxelX, voxelY, voxelZ);
                std::string voxelName = VoxelRegistry::getName(voxel.id);
                
                renderer.setSelection(voxelX, voxelY, voxelZ, inputState.layer);
                renderer.ensureLayerBuilt(world, inputState.layer);
                
                std::cout << "\n=== VOXEL SELECTED ===" << std::endl;
                std::cout << "Type: " << voxelName << std::endl;
                std::cout << "Position: (" << voxelX << ", " << voxelY << ", " << voxelZ << ")" << std::endl;
                std::cout << "ID: " << (int)voxel.id << std::endl;
                std::cout << "=====================\n" << std::endl;
            } else {
                renderer.clearSelection();
                renderer.ensureLayerBuilt(world, inputState.layer);
            }
        }
        
        mouseWasPressed = mousePressed;
        
        inputState.layer = std::max(0, std::min(inputState.layer, WORLD_DEPTH - 1));
        
        if (inputState.layer != previousLayer) {
            renderer.setLayer(inputState.layer);
            previousLayer = inputState.layer;
        }

        glClearColor(0.2f, 0.3f, 0.4f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);

        renderer.draw(w, h, camX, camY);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    renderer.cleanup();
    glDeleteTextures(1, &tex);
    glfwTerminate();
    return 0;
}