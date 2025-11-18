// main.cpp
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>

class KitchenObject {
protected:
    unsigned int VAO;
    int vertexCount;
public:
    KitchenObject(float* vertices, int size, int count) {
        vertexCount = count;
        unsigned int VBO;
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, size, vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // unbind for safety
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }

    // added optional offsetX/offsetY and scale parameters
    void draw(unsigned int shaderProgram, float r, float g, float b, float a = 1.0f,
        float offsetX = 0.0f, float offsetY = 0.0f, float scale = 1.0f) {
        glUseProgram(shaderProgram);
        int colorLoc = glGetUniformLocation(shaderProgram, "uColor");
        int offsetLoc = glGetUniformLocation(shaderProgram, "uOffset");
        int scaleLoc = glGetUniformLocation(shaderProgram, "uScale");

        // set color (with alpha)
        glUniform4f(colorLoc, r, g, b, a);
        // set offset and scale (vertex shader will apply)
        glUniform2f(offsetLoc, offsetX, offsetY);
        glUniform1f(scaleLoc, scale);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);
    }
};

// ---------------- Kitchen Scene ----------------
class KitchenScene {
public:
    bool gasLeak = false;
    unsigned int shaderProgram;
    KitchenObject* floor, * table, * stoveBase, * stoveBurner1, * stoveBurner2, * knob1, * knob2;
    KitchenObject* cylinderBody, * cylinderTop, * alertBox, * flame, * hazardTri, * hazardLine;

    std::vector<KitchenObject*> smokeClouds;

    // smoke state
    float smokeRise = 0.0f; // global rising offset

    KitchenScene(unsigned int program) {
        shaderProgram = program;

        float floorVerts[] = {
            -1.0f, -1.0f,  1.0f, -1.0f,  1.0f, -0.8f,
            -1.0f, -1.0f,  1.0f, -0.8f, -1.0f, -0.8f
        };
        float tableVerts[] = {
            -1.0f, -0.8f,  1.0f, -0.8f,  1.0f, -0.6f,
            -1.0f, -0.8f,  1.0f, -0.6f, -1.0f, -0.6f
        };

        // --- Stove (realistic) ---
        float stoveBaseVerts[] = {
            -0.8f, -0.6f,  -0.4f, -0.6f,  -0.4f, -0.3f,
            -0.8f, -0.6f,  -0.4f, -0.3f,  -0.8f, -0.3f
        };
        // Burners as circles (approximated with triangles)
        std::vector<float> burner1;
        int segs = 30;
        float cx1 = -0.7f, cy1 = -0.45f, r1 = 0.07f;
        for (int i = 0; i < segs; i++) {
            float a1 = 2 * 3.14159f * i / segs;
            float a2 = 2 * 3.14159f * (i + 1) / segs;
            burner1.push_back(cx1);
            burner1.push_back(cy1);
            burner1.push_back(cx1 + r1 * cos(a1));
            burner1.push_back(cy1 + r1 * sin(a1));
            burner1.push_back(cx1 + r1 * cos(a2));
            burner1.push_back(cy1 + r1 * sin(a2));
        }
        std::vector<float> burner2;
        float cx2 = -0.5f, cy2 = -0.45f, r2 = 0.07f;
        for (int i = 0; i < segs; i++) {
            float a1 = 2 * 3.14159f * i / segs;
            float a2 = 2 * 3.14159f * (i + 1) / segs;
            burner2.push_back(cx2);
            burner2.push_back(cy2);
            burner2.push_back(cx2 + r2 * cos(a1));
            burner2.push_back(cy2 + r2 * sin(a1));
            burner2.push_back(cx2 + r2 * cos(a2));
            burner2.push_back(cy2 + r2 * sin(a2));
        }

        // Knobs (small circles)
        std::vector<float> k1;
        float kx1 = -0.75f, ky1 = -0.6f, kr = 0.03f;
        for (int i = 0; i < segs; i++) {
            float a1 = 2 * 3.14159f * i / segs;
            float a2 = 2 * 3.14159f * (i + 1) / segs;
            k1.push_back(kx1);
            k1.push_back(ky1);
            k1.push_back(kx1 + kr * cos(a1));
            k1.push_back(ky1 + kr * sin(a1));
            k1.push_back(kx1 + kr * cos(a2));
            k1.push_back(ky1 + kr * sin(a2));
        }
        std::vector<float> k2;
        float kx2 = -0.55f, ky2 = -0.6f;
        for (int i = 0; i < segs; i++) {
            float a1 = 2 * 3.14159f * i / segs;
            float a2 = 2 * 3.14159f * (i + 1) / segs;
            k2.push_back(kx2);
            k2.push_back(ky2);
            k2.push_back(kx2 + kr * cos(a1));
            k2.push_back(ky2 + kr * sin(a1));
            k2.push_back(kx2 + kr * cos(a2));
            k2.push_back(ky2 + kr * sin(a2));
        }

        // --- Cylinder (realistic) ---
        float bodyVerts[] = {
             0.4f, -0.6f,  0.8f, -0.6f,  0.8f,  0.0f,
             0.4f, -0.6f,  0.8f,  0.0f,  0.4f,  0.0f
        };
        // Top semi-circle
        std::vector<float> cylTop;
        float ccx = 0.6f, ccy = 0.0f, rr = 0.2f;
        for (int i = 0; i <= segs; i++) {
            float a1 = 3.14159f * i / segs; // half circle
            cylTop.push_back(ccx);
            cylTop.push_back(ccy);
            cylTop.push_back(ccx + rr * cos(a1));
            cylTop.push_back(ccy + rr * sin(a1));
            cylTop.push_back(ccx + rr * cos(a1 + 3.14159f / segs));
            cylTop.push_back(ccy + rr * sin(a1 + 3.14159f / segs));
        }

        float alertVerts[] = {
            -0.15f, 0.6f,   0.15f, 0.6f,    0.15f, 0.85f,
            -0.15f, 0.6f,   0.15f, 0.85f,  -0.15f, 0.85f
        };
        float flameVerts[] = {
            -0.62f, -0.2f,  -0.55f, -0.05f,  -0.48f, -0.2f
        };
        float hazardTriVerts[] = {
            -0.1f, 0.62f,   0.1f, 0.62f,   0.0f, 0.82f
        };
        float hazardLineVerts[] = {
            -0.02f, 0.66f,   0.02f, 0.66f,   0.02f, 0.75f,
            -0.02f, 0.66f,   0.02f, 0.75f,  -0.02f, 0.75f
        };

        floor = new KitchenObject(floorVerts, sizeof(floorVerts), 6);
        table = new KitchenObject(tableVerts, sizeof(tableVerts), 6);
        stoveBase = new KitchenObject(stoveBaseVerts, sizeof(stoveBaseVerts), 6);
        stoveBurner1 = new KitchenObject(burner1.data(), burner1.size() * sizeof(float), burner1.size() / 2);
        stoveBurner2 = new KitchenObject(burner2.data(), burner2.size() * sizeof(float), burner2.size() / 2);
        knob1 = new KitchenObject(k1.data(), k1.size() * sizeof(float), k1.size() / 2);
        knob2 = new KitchenObject(k2.data(), k2.size() * sizeof(float), k2.size() / 2);
        cylinderBody = new KitchenObject(bodyVerts, sizeof(bodyVerts), 6);
        cylinderTop = new KitchenObject(cylTop.data(), cylTop.size() * sizeof(float), cylTop.size() / 2);
        alertBox = new KitchenObject(alertVerts, sizeof(alertVerts), 6);
        flame = new KitchenObject(flameVerts, sizeof(flameVerts), 3);
        hazardTri = new KitchenObject(hazardTriVerts, sizeof(hazardTriVerts), 3);
        hazardLine = new KitchenObject(hazardLineVerts, sizeof(hazardLineVerts), 6);

        // Smoke clouds (same as before)
        int cloudCount = 5;
        for (int i = 0; i < cloudCount; i++) {
            std::vector<float> verts;
            int segments = 20;
            float cx = 0.6f + 0.05f * i;
            float cy = -0.2f + 0.1f * i;
            float r = 0.08f;
            for (int j = 0; j < segments; j++) {
                float a1 = 2 * 3.14159f * j / segments;
                float a2 = 2 * 3.14159f * (j + 1) / segments;
                verts.push_back(cx);
                verts.push_back(cy);
                verts.push_back(cx + r * cos(a1));
                verts.push_back(cy + r * sin(a1));
                verts.push_back(cx + r * cos(a2));
                verts.push_back(cy + r * sin(a2));
            }
            smokeClouds.push_back(new KitchenObject(verts.data(), verts.size() * sizeof(float), verts.size() / 2));
        }
    }

    void draw(float time) {
        floor->draw(shaderProgram, 0.7f, 0.9f, 1.0f);
        table->draw(shaderProgram, 0.4f, 0.2f, 0.1f);

        // Stove
        stoveBase->draw(shaderProgram, 0.3f, 0.3f, 0.3f);
        stoveBurner1->draw(shaderProgram, 0.0f, 0.0f, 0.0f);
        stoveBurner2->draw(shaderProgram, 0.0f, 0.0f, 0.0f);
        knob1->draw(shaderProgram, 0.8f, 0.1f, 0.1f);
        knob2->draw(shaderProgram, 0.8f, 0.1f, 0.1f);

        // Cylinder
        cylinderBody->draw(shaderProgram, 0.8f, 0.1f, 0.1f);
        cylinderTop->draw(shaderProgram, 0.9f, 0.2f, 0.2f);

        if (gasLeak) {
            float intensity = (sin(time * 5.0f) + 1.0f) / 2.0f;
            alertBox->draw(shaderProgram, intensity, 0.0f, 0.0f);
            hazardTri->draw(shaderProgram, 1.0f, 1.0f, 0.0f);
            hazardLine->draw(shaderProgram, 0.0f, 0.0f, 0.0f);

            // Flame auto-grow + flicker
            float grow = 1.0f + 0.25f * sin(time * 6.0f);             // smooth grow
            float flicker = 0.6f + 0.4f * fabs(sin(time * 10.0f));    // brightness flicker
            flame->draw(shaderProgram, 1.0f, flicker, 0.0f, 1.0f, 0.0f, 0.0f, grow);

            // Smoke rising: compute base rise from time (wrap to keep small)
            float riseSpeed = 0.15f; // units per second
            float rise = fmod(time * riseSpeed, 1.6f); // loops after 1.6 units

            for (int i = 0; i < smokeClouds.size(); i++) {
                // slightly offset each cloud horizontally and vertically so they don't overlap exactly
                float xOff = 0.02f * (float)i * sin(time * 0.8f + i);
                float yOff = rise + 0.05f * (float)i;
                // alpha pulsing a bit for natural look
                float alpha = 0.25f + 0.15f * fabs(sin(time * 2.0f + i));
                smokeClouds[i]->draw(shaderProgram, 0.8f, 0.8f, 0.8f, alpha, xOff, yOff, 1.0f);
            }
        }
        else {
            alertBox->draw(shaderProgram, 0.0f, 1.0f, 0.0f);
        }
    }
};

// ---------------- Shader Code ----------------
const char* vertexShaderSrc = R"(
    #version 330 core
    layout(location = 0) in vec2 aPos;
    uniform vec2 uOffset;  // offset applied to every vertex (in NDC)
    uniform float uScale;  // uniform scale applied to vertex positions
    void main() {
        vec2 p = aPos * uScale + uOffset;
        gl_Position = vec4(p, 0.0, 1.0);
    }
)";
const char* fragmentShaderSrc = R"(
    #version 330 core
    uniform vec4 uColor;
    out vec4 FragColor;
    void main() {
        FragColor = uColor;
    }
)";

unsigned int compileShader(unsigned int type, const char* src) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    // optional: check compile status (omitted for brevity)
    return shader;
}
unsigned int createProgram() {
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexShaderSrc);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSrc);
    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

// ---------------- Main ----------------
int main() {
    if (!glfwInit()) {
        std::cerr << "GLFW init failed\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win = glfwCreateWindow(800, 600, "2D smart Kitchen Gas Alert (Realistic Stove & Cylinder)", NULL, NULL);
    if (!win) {
        std::cerr << "Window creation failed\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        glfwTerminate();
        return -1;
    }

    unsigned int shaderProgram = createProgram();
    glUseProgram(shaderProgram);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    KitchenScene scene(shaderProgram);

    std::cout << "Press L to toggle gas leak\n";

    while (!glfwWindowShouldClose(win)) {
        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(win, true);

        if (glfwGetKey(win, GLFW_KEY_L) == GLFW_PRESS) {
            scene.gasLeak = !scene.gasLeak;
            std::cout << "Gas Leak: " << (scene.gasLeak ? "ON" : "OFF") << std::endl;
            while (glfwGetKey(win, GLFW_KEY_L) == GLFW_PRESS)
                glfwPollEvents();
        }

        glClearColor(0.9f, 0.95f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        float time = (float)glfwGetTime();
        scene.draw(time);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
