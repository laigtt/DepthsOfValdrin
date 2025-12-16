#include "Shader.h"
#include <iostream>

static GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation failed:\n" << infoLog << std::endl;
        return 0;
    }
    return shader;
}

GLuint createShaderProgram() {
    const char* vertexShader = R"(
        #version 330 core
        layout(location = 0) in vec2 aPos;
        layout(location = 1) in vec2 aUV;
        layout(location = 2) in vec3 aColor;
        
        out vec2 vUV;
        out vec3 vColor;
        
        uniform vec2 uScreen;
        uniform vec2 uCamera;
        
        void main() {
            // Apply camera offset in vertex shader (GPU-side transform!)
            vec2 worldPos = aPos + uCamera;
            vec2 ndc = (worldPos / uScreen) * 2.0 - 1.0;
            ndc.y = -ndc.y;
            gl_Position = vec4(ndc, 0.0, 1.0);
            vUV = aUV;
            vColor = aColor;
        }
    )";

    const char* fragmentShader = R"(
        #version 330 core
        in vec2 vUV;
        in vec3 vColor;
        out vec4 FragColor;
        
        uniform sampler2D uTex;
        
        void main() {
            vec4 tex = texture(uTex, vUV);
            FragColor = tex * vec4(vColor, 1.0);
        }
    )";

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShader);

    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Shader linking failed:\n" << infoLog << std::endl;
        return 0;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}