#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include "Camera.h"
#include "MancalaBoard.h"
#include "Model.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <unistd.h>
#include <ctime> 

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Camera
Camera camera(glm::vec3(0.0f, 15.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -60.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
bool cursorEnabled = true; 
float deltaTime = 0.0f;
float lastFrame = 0.0f;
bool mouseWasDown = false; 

// --- VARIABLES ---
std::vector<unsigned int> availableTextures;
const char* textureNames[] = { "Wood (Default)", "Marble", "Concrete/Stone" };
int currentTextureIdx = 0; 

// Colors
glm::vec3 seedColor = glm::vec3(0.6f, 0.6f, 0.55f);     // Grey Stones
glm::vec3 hoverColor = glm::vec3(1.0f, 1.0f, 0.0f);     // Yellow Highlight
glm::vec3 backgroundColor = glm::vec3(0.2f, 0.2f, 0.2f); // Dark Gray BG

// Fallback Colors (Used if texture fails to load)
glm::vec3 woodColorFallback = glm::vec3(0.55f, 0.35f, 0.15f); // Brown
glm::vec3 tableColorFallback = glm::vec3(0.15f, 0.15f, 0.15f); // Dark Grey

// Lighting 
glm::vec3 lightPos = glm::vec3(0.0f, 10.0f, 5.0f);
glm::vec3 lightAmbient = glm::vec3(0.4f, 0.4f, 0.4f); // Increased brightness
glm::vec3 lightDiffuse = glm::vec3(0.8f, 0.8f, 0.8f);
glm::vec3 lightSpecular = glm::vec3(1.0f, 1.0f, 1.0f);

// Board Manipulation
glm::vec3 defaultBoardTranslation = glm::vec3(-0.65f, -0.5f, -0.05f);
glm::vec3 boardTranslation = defaultBoardTranslation;
float boardRotationX = -90.0f;
bool isWireframe = false;

// Seeds Logic
float seedGap = 1.8f;          
float seedRowOffset = 2.0f;    
float seedHeightOffset = 0.0f;
float seedXOffset = 0.0f;

glm::vec3 pitOffsets[14] = {
    glm::vec3(0.2f, 0.0f, 0.0f), glm::vec3(0.1f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f),
    glm::vec3(-0.1f, 0.0f, 0.0f), glm::vec3(-0.1f, 0.0f, 0.0f), glm::vec3(-0.25f, 0.0f, 0.0f),
    glm::vec3(2.6f, 0.0f, 0.25f), glm::vec3(-0.2f, 0.0f, 0.35f), glm::vec3(-0.1f, 0.0f, 0.5f),
    glm::vec3(-0.05f, 0.0f, 0.5f), glm::vec3(0.0f, 0.0f, 0.55f), glm::vec3(0.1f, 0.0f, 0.55f),
    glm::vec3(0.1f, 0.0f, 0.5f), glm::vec3(0.65f, 0.0f, 0.2f)
};

glm::vec3 getPitPosition(int i) {
    glm::vec3 pos;
    float zOffset = seedRowOffset / 2.0f;
    if (i < 6) pos = glm::vec3(seedXOffset + (-2.5f + i * seedGap), seedHeightOffset, zOffset);
    else if (i == 6) pos = glm::vec3(seedXOffset + (3.5f * seedGap / 1.15f), seedHeightOffset, 0.0f); 
    else if (i < 13) pos = glm::vec3(seedXOffset + (-2.5f + (12 - i) * seedGap), seedHeightOffset, -zOffset);
    else pos = glm::vec3(seedXOffset + (-3.5f * seedGap / 1.15f), seedHeightOffset, 0.0f);
    pos += pitOffsets[i];
    pos += (boardTranslation - defaultBoardTranslation);
    return pos;
}

// Audio
ma_engine audio_engine;
void playSound(const char* type) {
    if (strcmp(type, "move") == 0) ma_engine_play_sound(&audio_engine, "assets/sounds/move.wav", NULL);
    else if (strcmp(type, "win") == 0) ma_engine_play_sound(&audio_engine, "assets/sounds/win.wav", NULL);
}

// Texture Loader (Returns 0 on fail)
unsigned int loadTexture(char const * path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        std::cout << "SUCCESS: Loaded texture " << path << std::endl;
        return textureID; // Return valid ID
    } else {
        std::cout << "ERROR: Failed to load texture at " << path << std::endl;
        stbi_image_free(data);
        return 0; // Return 0 (Invalid)
    }
}

// Forward Declarations
void processInput(GLFWwindow *window);
void setupStage();
void renderSphere();
bool raySphereIntersect(glm::vec3 ro, glm::vec3 rd, glm::vec3 sc, float sr, float &t);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

struct MovingSeed { int targetPitIndex; glm::vec3 startPos, endPos; float progress, speed, delay; bool active, landed; };
std::vector<MovingSeed> activeAnimations;
bool isAnimating = false;
int visualPits[14], pendingMoveSource = -1;

void prepareAnimation(int pitIndex, int currentPlayer, const std::vector<int>& currentBoard) {
    activeAnimations.clear();
    int seeds = currentBoard[pitIndex];
    visualPits[pitIndex] = 0;
    glm::vec3 startPos = getPitPosition(pitIndex); startPos.y += 0.5f; 
    int currentPit = pitIndex, seedsLeft = seeds, animIndex = 0;
    while (seedsLeft > 0) {
        currentPit = (currentPit + 1) % 14;
        if (currentPlayer == 1 && currentPit == 13) continue;
        if (currentPlayer == 2 && currentPit == 6) continue;
        glm::vec3 endPos = getPitPosition(currentPit);
        endPos.x += ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
        endPos.z += ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
        activeAnimations.push_back({currentPit, startPos, endPos, 0.0f, 4.0f, animIndex * 0.1f, true, false});
        seedsLeft--; animIndex++;
    }
    isAnimating = true; pendingMoveSource = pitIndex;
}

unsigned int planeVAO, sphereVAO, indexCount;

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mancala 3D", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    glewInit();
    ma_engine_init(NULL, &audio_engine);
    glEnable(GL_DEPTH_TEST);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    Shader ourShader("assets/shaders/default.vert", "assets/shaders/default.frag");
    MancalaBoard board;
    for(int i=0; i<14; i++) visualPits[i] = board.pits[i];

    Model boardModel("assets/models/tinker.obj");
    setupStage();

    // --- LOAD TEXTURES SAFELY ---
    unsigned int texWood   = loadTexture("assets/images/mancala.png"); 
    unsigned int texMarble = loadTexture("assets/images/marble.png");  
    unsigned int texStone  = loadTexture("assets/images/concrete.png"); 
    
    // Store in vector
    availableTextures.push_back(texWood);
    availableTextures.push_back(texMarble);
    availableTextures.push_back(texStone);

    unsigned int tableTexture = loadTexture("assets/images/window.png"); 

    ourShader.use();
    ourShader.setInt("diffuseTexture", 0);

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Raycasting
        int w, h; glfwGetWindowSize(window, &w, &h);
        double mx, my; glfwGetCursorPos(window, &mx, &my);
        float x = (2.0f * mx) / w - 1.0f;
        float y = 1.0f - (2.0f * my) / h;
        
        glm::mat4 proj = glm::perspective(glm::radians(camera.Zoom), (float)w / (float)h, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        
        glm::vec4 ray_eye = glm::inverse(proj) * glm::vec4(x, y, -1.0f, 1.0f);
        glm::vec3 ray_wor = glm::normalize(glm::vec3(glm::inverse(view) * glm::vec4(ray_eye.x, ray_eye.y, -1.0f, 0.0f)));

        processInput(window);

        // UI
        ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();
        {
            ImGui::Begin("Settings");
            ImGui::Text("Scores: P1: %d | P2: %d", board.pits[6], board.pits[13]);
            
            ImGui::Separator();
            ImGui::Text("Appearance");
            
            // Texture Selector
            ImGui::Combo("Board Texture", &currentTextureIdx, textureNames, 3);
            ImGui::ColorEdit3("Seed Color", (float*)&seedColor);
            
            ImGui::Separator();
            ImGui::Text("Controls");
            ImGui::Checkbox("Wireframe", &isWireframe);
            ImGui::SliderFloat3("Board Pos", glm::value_ptr(boardTranslation), -5.0f, 5.0f);
            
            // Lighting Controls (Simple)
            ImGui::Separator();
            if (ImGui::CollapsingHeader("Light Controls")) {
                ImGui::SliderFloat3("Position", (float*)&lightPos, -20.0f, 20.0f);
                ImGui::ColorEdit3("Ambient", (float*)&lightAmbient);
            }

            if(ImGui::Button("Reset Game")) { board.reset(); for(int i=0; i<14; i++) visualPits[i]=board.pits[i]; }
            ImGui::End();
        }

        // Logic
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !mouseWasDown && !ImGui::GetIO().WantCaptureMouse) {
            for (int i = 0; i < 14; i++) {
                if (i == 6 || i == 13) continue;
                float t;
                if (raySphereIntersect(camera.Position, ray_wor, getPitPosition(i), 0.8f, t)) {
                    if (((board.currentPlayer == 1 && i < 6) || (board.currentPlayer == 2 && i > 6)) && board.pits[i] > 0) {
                        prepareAnimation(i, board.currentPlayer, board.pits);
                        playSound("move");
                    }
                    break;
                }
            }
            mouseWasDown = true;
        } else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE) mouseWasDown = false;

        if (isAnimating) {
            bool done = true;
            for (auto &anim : activeAnimations) {
                if (!anim.active) continue;
                if (anim.delay > 0) { anim.delay -= deltaTime; done = false; continue; }
                anim.progress += anim.speed * deltaTime;
                if (anim.progress >= 1.0f) { anim.active = false; visualPits[anim.targetPitIndex]++; }
                else done = false;
            }
            if (done) { isAnimating = false; board.makeMove(pendingMoveSource); for(int i=0; i<14; i++) visualPits[i] = board.pits[i]; }
        }

        // RENDER
        glClearColor(backgroundColor.x, backgroundColor.y, backgroundColor.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glPolygonMode(GL_FRONT_AND_BACK, isWireframe ? GL_LINE : GL_FILL);

        ourShader.use();
        ourShader.setMat4("projection", proj); 
        ourShader.setMat4("view", view);
        ourShader.setVec3("viewPos", camera.Position);
        
        ourShader.setVec3("lightPos", lightPos); 
        ourShader.setVec3("lightAmbient", lightAmbient);
        ourShader.setVec3("lightDiffuse", lightDiffuse);
        ourShader.setVec3("lightSpecular", lightSpecular);

        // 1. Draw Table (FAIL-SAFE TEXTURE LOGIC)
        glActiveTexture(GL_TEXTURE0); 
        if (tableTexture != 0) {
            // Texture Loaded -> Use Texture + White Tint
            ourShader.setBool("useTexture", true);
            ourShader.setVec3("objectColor", glm::vec3(1.0f)); 
            glBindTexture(GL_TEXTURE_2D, tableTexture);
        } else {
            // Texture Failed -> Use Color (Dark Grey)
            ourShader.setBool("useTexture", false);
            ourShader.setVec3("objectColor", tableColorFallback); 
        }
        
        ourShader.setMat4("model", glm::mat4(1.0f));
        glBindVertexArray(planeVAO); 
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // 2. Draw Board (FAIL-SAFE TEXTURE LOGIC)
        unsigned int texToBind = availableTextures[currentTextureIdx];
        glActiveTexture(GL_TEXTURE0);

        if (texToBind != 0) {
            // Texture Loaded -> Use it with White Tint
            ourShader.setBool("useTexture", true);
            ourShader.setVec3("objectColor", glm::vec3(1.0f)); 
            glBindTexture(GL_TEXTURE_2D, texToBind); 
        } else {
            // Texture Missing -> Use Brown Wood Color
            ourShader.setBool("useTexture", false);
            ourShader.setVec3("objectColor", woodColorFallback);
        }
        
        glm::mat4 m = glm::translate(glm::mat4(1.0f), boardTranslation);
        m = glm::scale(m, glm::vec3(0.05f));
        m = glm::rotate(m, glm::radians(boardRotationX), glm::vec3(1.0f, 0.0f, 0.0f));
        ourShader.setMat4("model", m);
        boardModel.Draw(ourShader);

        // 3. Draw Seeds (NO TEXTURE - Always Color)
        ourShader.setBool("useTexture", false); 
        
        for (int i = 0; i < 14; i++) {
            glm::vec3 pPos = getPitPosition(i);
            
            // Hover Logic
            bool isHovered = false;
            if (!isAnimating && i != 6 && i != 13) {
                float t;
                if (raySphereIntersect(camera.Position, ray_wor, pPos, 0.8f, t)) {
                    if ((board.currentPlayer == 1 && i < 6) || (board.currentPlayer == 2 && i > 6)) isHovered = true;
                }
            }

            if (isHovered) ourShader.setVec3("objectColor", hoverColor); // Yellow
            else ourShader.setVec3("objectColor", seedColor);        

            for (int s = 0; s < visualPits[i]; s++) {
                float rAngle = (s * 137.5f), rDist = glm::min(0.5f, 0.22f * sqrt((float)s));
                glm::mat4 sm = glm::translate(glm::mat4(1.0f), pPos + glm::vec3(rDist*cos(glm::radians(rAngle)), (s/5)*0.15f, rDist*sin(glm::radians(rAngle))));
                ourShader.setMat4("model", glm::scale(sm, glm::vec3(0.2f)));
                renderSphere();
            }
        }

        // Moving Seeds
        if (isAnimating) {
            ourShader.setVec3("objectColor", seedColor);
            for (auto &anim : activeAnimations) {
                if (anim.delay > 0 || !anim.active) continue;
                glm::vec3 curr = glm::mix(anim.startPos, anim.endPos, anim.progress);
                curr.y += sin(anim.progress * 3.14159f) * 2.5f;
                ourShader.setMat4("model", glm::scale(glm::translate(glm::mat4(1.0f), curr), glm::vec3(0.2f)));
                renderSphere();
            }
        }

        ImGui::Render(); ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window); glfwPollEvents();
    }
    glfwTerminate(); return 0;
}

// ... (Helpers setupStage, renderSphere, raySphereIntersect, processInput, mouse_callback, scroll_callback remain identical to previous answer) ...
void setupStage() {
    float v[] = { 
        25.f,-2.f,25.f,  0.f,1.f,0.f,  25.f,0.f, 
        -25.f,-2.f,25.f, 0.f,1.f,0.f,  0.f,0.f, 
        -25.f,-2.f,-25.f,0.f,1.f,0.f,  0.f,25.f, 
        
        25.f,-2.f,25.f,  0.f,1.f,0.f,  25.f,0.f, 
        -25.f,-2.f,-25.f,0.f,1.f,0.f,  0.f,25.f, 
        25.f,-2.f,-25.f, 0.f,1.f,0.f,  25.f,25.f 
    };
    unsigned int vbo; glGenVertexArrays(1, &planeVAO); glGenBuffers(1, &vbo);
    glBindVertexArray(planeVAO); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8*4, (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8*4, (void*)(3*4)); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8*4, (void*)(6*4)); glEnableVertexAttribArray(2);
}

void renderSphere() {
    if (sphereVAO == 0) {
        std::vector<glm::vec3> p; std::vector<unsigned int> ind;
        for (int y=0; y<=20; y++) for (int x=0; x<=20; x++) {
            float xf=(float)x/20, yf=(float)y/20;
            p.push_back(glm::vec3(cos(xf*2*3.14)*sin(yf*3.14), cos(yf*3.14), sin(xf*2*3.14)*sin(yf*3.14)));
        }
        for (int y=0; y<20; y++) { for (int x=0; x<=20; x++) { ind.push_back(y*21+x); ind.push_back((y+1)*21+x); } }
        indexCount = ind.size(); unsigned int vbo, ebo; glGenVertexArrays(1, &sphereVAO); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
        glBindVertexArray(sphereVAO); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, p.size()*sizeof(glm::vec3), &p[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ind.size()*sizeof(unsigned int), &ind[0], GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3*4, (void*)0); glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3*4, (void*)0); glEnableVertexAttribArray(1);
    }
    glBindVertexArray(sphereVAO); glDrawElements(GL_TRIANGLE_STRIP, indexCount, GL_UNSIGNED_INT, 0);
}

bool raySphereIntersect(glm::vec3 ro, glm::vec3 rd, glm::vec3 sc, float sr, float &t) {
    glm::vec3 L = sc - ro; float tca = glm::dot(L, rd); if (tca < 0) return false;
    float d2 = glm::dot(L, L) - tca * tca; if (d2 > sr * sr) return false;
    t = tca - sqrt(sr * sr - d2); return true;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
        cursorEnabled = !cursorEnabled; glfwSetInputMode(window, GLFW_CURSOR, cursorEnabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        usleep(200000); 
    }
    if (!cursorEnabled) {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }
void mouse_callback(GLFWwindow* window, double x, double y) {
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; }
    if (!cursorEnabled) camera.ProcessMouseMovement(x - lastX, lastY - y);
    lastX = x; lastY = y;
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {}