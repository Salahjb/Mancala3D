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
#include <ctime> // For srand

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

// Audio Engine Global
ma_engine audio_engine;

// Simple Sound Generator
void playSound(const char* type) {
    if (strcmp(type, "move") == 0) {
        // High pitch short beep for move
        ma_engine_play_sound(&audio_engine, "assets/sounds/move.wav", NULL); 
    } else if (strcmp(type, "win") == 0) {
        ma_engine_play_sound(&audio_engine, "assets/sounds/win.wav", NULL);
    }
}

// Forward Declarations
void prepareAnimation(int pitIndex, int currentPlayer, const std::vector<int>& currentBoard);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
bool raySphereIntersect(glm::vec3 ray_origin, glm::vec3 ray_direction, glm::vec3 sphere_center, float sphere_radius, float &t);
void renderSphere();

// Settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Camera - Standard Top-Down View
Camera camera(glm::vec3(0.0f, 15.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -60.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
bool cursorEnabled = true; // Default: Game Mode (Cursor Visible)

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Customization
glm::vec3 boardColor = glm::vec3(0.5f, 0.35f, 0.05f); // Wooden board tint
glm::vec3 seedColor = glm::vec3(152.0f/255.0f, 153.0f/255.0f, 141.0f/255.0f); // Matched to image
glm::vec3 lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
glm::vec3 lightPos = glm::vec3(0.0f, 10.0f, 5.0f);
glm::vec3 tableColor = glm::vec3(0.2f, 0.2f, 0.2f);

// Model Alignment & Stage
glm::vec3 boardScale = glm::vec3(0.05f, 0.05f, 0.05f); 
glm::vec3 boardTranslation = glm::vec3(-0.65f, -0.5f, -0.05f);
float boardRotationX = -90.0f;
float seedHeightOffset = 0.0f;
float seedGap = 1.8f;          
float seedRowOffset = 2.0f;    
float seedXOffset = 0.0f;      

bool mouseWasDown = false;
bool showPitBases = false; 

// Manual Per-Pit Offsets (Final Calibration)
glm::vec3 pitOffsets[14] = {
    glm::vec3(0.2f, 0.0f, 0.0f),   // Pit 0
    glm::vec3(0.1f, 0.0f, 0.0f),   // Pit 1
    glm::vec3(0.0f, 0.0f, 0.0f),   // Pit 2
    glm::vec3(-0.1f, 0.0f, 0.0f),  // Pit 3
    glm::vec3(-0.1f, 0.0f, 0.0f),  // Pit 4
    glm::vec3(-0.25f, 0.0f, 0.0f), // Pit 5
    glm::vec3(2.6f, 0.0f, 0.25f),  // Pit 6 (Store Right)
    glm::vec3(-0.2f, 0.0f, 0.35f), // Pit 7
    glm::vec3(-0.1f, 0.0f, 0.5f),  // Pit 8
    glm::vec3(-0.05f, 0.0f, 0.5f), // Pit 9
    glm::vec3(0.0f, 0.0f, 0.55f),  // Pit 10
    glm::vec3(0.1f, 0.0f, 0.55f),  // Pit 11
    glm::vec3(0.1f, 0.0f, 0.5f),   // Pit 12
    glm::vec3(0.65f, 0.0f, 0.2f)   // Pit 13 (Store Left)
};

// Stage Geometry
unsigned int planeVAO, planeVBO;
void setupStage() {
    float planeVertices[] = {
        // positions          // normals         // texcoords
         25.0f, -2.0f,  25.0f,  0.0f, 1.0f, 0.0f,  25.0f,  0.0f,
        -25.0f, -2.0f,  25.0f,  0.0f, 1.0f, 0.0f,   0.0f,  0.0f,
        -25.0f, -2.0f, -25.0f,  0.0f, 1.0f, 0.0f,   0.0f, 25.0f,

         25.0f, -2.0f,  25.0f,  0.0f, 1.0f, 0.0f,  25.0f,  0.0f,
        -25.0f, -2.0f, -25.0f,  0.0f, 1.0f, 0.0f,   0.0f, 25.0f,
         25.0f, -2.0f, -25.0f,  0.0f, 1.0f, 0.0f,  25.0f, 25.0f
    };
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glBindVertexArray(0);
}

// Simple Disc/Circle for Pit Base
unsigned int discVAO = 0;
void renderDisc() {
    if (discVAO == 0) {
        float vertices[32 * 3];
        for(int i = 0; i < 32; i++) {
            float angle = 2.0f * 3.14159f * i / 32.0f;
            vertices[i*3] = cos(angle);
            vertices[i*3 + 1] = 0.0f;
            vertices[i*3 + 2] = sin(angle);
        }
        unsigned int vbo;
        glGenVertexArrays(1, &discVAO);
        glGenBuffers(1, &vbo);
        glBindVertexArray(discVAO);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    }
    glBindVertexArray(discVAO);
    glDrawArrays(GL_LINE_LOOP, 0, 32);
}

// Helper to calculate pit position
glm::vec3 getPitPosition(int i, float sX, float sGap, float sHeight, float sRow) {
    glm::vec3 pos;
    float zOffset = sRow / 2.0f;
    if (i < 6) pos = glm::vec3(sX + (-2.5f + i * sGap), sHeight, zOffset);
    else if (i == 6) pos = glm::vec3(sX + (3.5f * sGap / 1.15f), sHeight, 0.0f); 
    else if (i < 13) pos = glm::vec3(sX + (-2.5f + (12 - i) * sGap), sHeight, -zOffset);
    else pos = glm::vec3(sX + (-3.5f * sGap / 1.15f), sHeight, 0.0f);
    
    // Apply manual offset
    pos += pitOffsets[i];
    return pos;
}


// Sphere Generation
unsigned int sphereVAO = 0;
unsigned int indexCount;
void renderSphere() {
    if (sphereVAO == 0) {
        glGenVertexArrays(1, &sphereVAO);

        unsigned int vbo, ebo;
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        std::vector<glm::vec3> positions;
        std::vector<glm::vec2> uv;
        std::vector<glm::vec3> normals;
        std::vector<unsigned int> indices;

        const unsigned int X_SEGMENTS = 32;
        const unsigned int Y_SEGMENTS = 32;
        const float PI = 3.14159265359f;

        for (unsigned int x = 0; x <= X_SEGMENTS; ++x) {
            for (unsigned int y = 0; y <= Y_SEGMENTS; ++y) {
                float xSegment = (float)x / (float)X_SEGMENTS;
                float ySegment = (float)y / (float)Y_SEGMENTS;
                float xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
                float yPos = std::cos(ySegment * PI);
                float zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);

                positions.push_back(glm::vec3(xPos, yPos, zPos));
                uv.push_back(glm::vec2(xSegment, ySegment));
                normals.push_back(glm::vec3(xPos, yPos, zPos));
            }
        }

        bool oddRow = false;
        for (unsigned int y = 0; y < Y_SEGMENTS; ++y) {
            if (!oddRow) {
                for (unsigned int x = 0; x <= X_SEGMENTS; ++x) {
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                }
            } else {
                for (int x = X_SEGMENTS; x >= 0; --x) {
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                }
            }
            oddRow = !oddRow;
        }
        indexCount = static_cast<unsigned int>(indices.size());

        std::vector<float> data;
        for (unsigned int i = 0; i < positions.size(); ++i) {
            data.push_back(positions[i].x);
            data.push_back(positions[i].y);
            data.push_back(positions[i].z);
            if (normals.size() > 0) {
                data.push_back(normals[i].x);
                data.push_back(normals[i].y);
                data.push_back(normals[i].z);
            }
            if (uv.size() > 0) {
                data.push_back(uv[i].x);
                data.push_back(uv[i].y);
            }
        }

        glBindVertexArray(sphereVAO);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), &data[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
        
        float stride = (3 + 3 + 2) * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    }

    glBindVertexArray(sphereVAO);
    glDrawElements(GL_TRIANGLE_STRIP, indexCount, GL_UNSIGNED_INT, 0);
}

struct MovingSeed {
    int targetPitIndex;     // Where it is going (to increment visual counter on arrival)
    glm::vec3 startPos;
    glm::vec3 endPos;
    float progress;         // 0.0 to 1.0
    float speed;            // Speed of this specific seed
    float delay;            // Time to wait before starting
    bool active;
    bool landed;            // Has it hit the destination?
};
std::vector<MovingSeed> activeAnimations;
bool isAnimating = false;
int visualPits[14]; // The array we actually draw static seeds from
int pendingMoveSource = -1; // We store which pit was clicked to execute logic later

// Animation Settings
const float ANIM_SPEED = 4.0f;
const float ARC_HEIGHT = 2.5f; // How high the seeds jump
const float STAGGER_DELAY = 0.1f; 

// Helper to simulate the path logic for animation
void prepareAnimation(int pitIndex, int currentPlayer, const std::vector<int>& currentBoard) {
    activeAnimations.clear();
    
    int seeds = currentBoard[pitIndex];
    visualPits[pitIndex] = 0; // Immediately pick up visually
    
    // Position of the hand (start of arc) - slightly above the source pit
    glm::vec3 startPos = getPitPosition(pitIndex, seedXOffset, seedGap, seedHeightOffset, seedRowOffset);
    startPos.y += 0.5f; 

    int currentPit = pitIndex;
    int seedsLeft = seeds;
    int animIndex = 0;

    // Simulate the sowing loop purely for coordinates
    while (seedsLeft > 0) {
        currentPit = (currentPit + 1) % 14;

        // Skip opponent's store
        if (currentPlayer == 1 && currentPit == 13) continue;
        if (currentPlayer == 2 && currentPit == 6) continue;

        // Calculate Target Position
        glm::vec3 endPos = getPitPosition(currentPit, seedXOffset, seedGap, seedHeightOffset, seedRowOffset);
        float jitterX = ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
        float jitterZ = ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
        endPos.x += jitterX;
        endPos.z += jitterZ;

        MovingSeed ms;
        ms.startPos = startPos;
        ms.endPos = endPos;
        ms.targetPitIndex = currentPit;
        ms.progress = 0.0f;
        ms.speed = ANIM_SPEED;
        ms.delay = animIndex * STAGGER_DELAY; // One after another
        ms.active = true;
        ms.landed = false;

        activeAnimations.push_back(ms);
        seedsLeft--;
        animIndex++;
    }
    
    isAnimating = true;
    pendingMoveSource = pitIndex;
}


int main() {
    std::cout << "Starting Mancala 3D..." << std::endl;
    std::srand(std::time(0)); // Seed random for jitter

    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) std::cout << "Current working directory: " << cwd << std::endl;

    if (!glfwInit()) { std::cerr << "Failed to initialize GLFW!" << std::endl; return -1; }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mancala 3D - OpenGL", NULL, NULL);
    if (window == NULL) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); // Default Visible

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) std::cerr << "Warning: GLEW Init failed." << std::endl;

    // Initialize Audio
    if (ma_engine_init(NULL, &audio_engine) != MA_SUCCESS) {
        std::cerr << "Failed to initialize audio engine." << std::endl;
    }

    glEnable(GL_DEPTH_TEST);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    Shader ourShader("assets/shaders/default.vert", "assets/shaders/default.frag");
    MancalaBoard board;       // Visual Board (What we draw)
    
    // Sync Visual State
    for(int i=0; i<14; i++) visualPits[i] = board.pits[i];

    std::string modelPath = "assets/models/tinker.obj";
    std::ifstream f(modelPath.c_str());
    if (f.good()) std::cout << "SUCCESS: Model file found." << std::endl;
    else std::cerr << "ERROR: Model file NOT found!" << std::endl;
    
    Model boardModel(modelPath);
    setupStage();

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Dynamic Window/Framebuffer resizing handling
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);

        int window_w, window_h;
        glfwGetWindowSize(window, &window_w, &window_h);

        processInput(window);

        // --- NEW: Calculate Mouse Ray Per Frame for Hover Logic ---
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        
        float x = (2.0f * xpos) / window_w - 1.0f;
        float y = 1.0f - (2.0f * ypos) / window_h;
        
        glm::vec4 ray_clip = glm::vec4(x, y, -1.0f, 1.0f);
        
        // Define Projection AND View matrices here
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)window_w / (float)window_h, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix(); // <--- THIS WAS MISSING
        
        glm::vec4 ray_eye = glm::inverse(projection) * ray_clip;
        ray_eye = glm::vec4(ray_eye.x, ray_eye.y, -1.0f, 0.0f);
        
        // Use the 'view' variable we just defined
        glm::vec3 ray_wor = glm::vec3(glm::inverse(view) * ray_eye);
        ray_wor = glm::normalize(ray_wor);
        // ----------------------------------------------------------

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        {
            // --- Window 1: Game Status ---
            ImGui::Begin("Game Status");
            
            // Scoreboard with colors
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "Player 1 Score: %d", board.pits[6]);
            ImGui::SameLine();
            ImGui::Text(" | ");
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), "Player 2 Score: %d", board.pits[13]);
            
            ImGui::Separator();

            if (board.isGameOver()) {
                int winner = board.getWinner();
                ImGui::SetWindowFontScale(1.5f); // Make text bigger
                if (winner == 0) ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "GAME OVER: It's a DRAW!");
                else if (winner == 1) ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "GAME OVER: Player 1 WINS!");
                else ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), "GAME OVER: Player 2 WINS!");
                ImGui::SetWindowFontScale(1.0f); // Reset font scale
            } else {
                // Turn Indicator
                if (board.currentPlayer == 1) 
                    ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), ">> Current Turn: Player 1");
                else 
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), ">> Current Turn: Player 2");
            }
            
            ImGui::End();

            // --- Window 2: Settings ---
            ImGui::Begin("Settings & Controls");
            ImGui::ColorEdit3("Board Color", (float*)&boardColor);
            ImGui::ColorEdit3("Seed Color", (float*)&seedColor);
            ImGui::SliderFloat3("Light Position", (float*)&lightPos, -10.0f, 10.0f);
            
            ImGui::Separator();
            ImGui::Checkbox("Show Pit Bases", &showPitBases);
            
            if (ImGui::Button("Reset Game")) {
                board.reset();
                for(int i=0; i<14; i++) visualPits[i] = board.pits[i]; // Sync
                isAnimating = false;
                activeAnimations.clear();
            }
            ImGui::Separator();
            ImGui::Text("Controls:");
            ImGui::Text("- Left Click on Pits: Play Game");
            ImGui::Text("- TAB: Toggle Camera Fly Mode");
            ImGui::Text("- W/A/S/D: Move Camera (in Fly Mode)");
            ImGui::End();
        }

        // Mouse Picking Logic (Click Event)
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            // Don't process clicks if interacting with ImGui
            if (!ImGui::GetIO().WantCaptureMouse && !mouseWasDown) {
                // Ray calculated above is reused here
                for (int i = 0; i < 14; ++i) {
                    glm::vec3 pitPos = getPitPosition(i, seedXOffset, seedGap, seedHeightOffset, seedRowOffset);
                    if (i == 6 || i == 13) continue; 
                    
                    float t;
                    if (raySphereIntersect(camera.Position, ray_wor, pitPos, 0.8f, t)) {
                        
                        // Logic Check: Is it a valid move? (Not empty, Correct Player)
                        bool validTurn = (board.currentPlayer == 1 && i >= 0 && i < 6) || 
                                         (board.currentPlayer == 2 && i >= 7 && i < 13);
                        
                        if (validTurn && board.pits[i] > 0) {
                            // Start Animation Sequence
                            prepareAnimation(i, board.currentPlayer, board.pits);
                            playSound("move"); // Sound at start of pickup
                        }
                        break;
                    }
                }
                mouseWasDown = true;
            }
        } else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE) {
            mouseWasDown = false;
        }

        // Animation Update Logic
        if (isAnimating) {
            bool allFinished = true;
            
            for (auto &anim : activeAnimations) {
                if (!anim.active) continue;

                if (anim.delay > 0.0f) {
                    anim.delay -= deltaTime;
                    allFinished = false;
                    continue;
                }

                anim.progress += anim.speed * deltaTime;

                // Check if landed
                if (anim.progress >= 1.0f) {
                    anim.progress = 1.0f;
                    anim.active = false;
                    
                    // Add to visual destination pit
                    if (!anim.landed) {
                        visualPits[anim.targetPitIndex]++;
                        anim.landed = true;
                    }
                } else {
                    allFinished = false;
                }
            }

            // If all animations are done, perform the REAL logic to handle captures/turns
            if (allFinished) {
                isAnimating = false;
                
                // Execute actual game logic
                board.makeMove(pendingMoveSource); 
                
                // Check win condition
                if (board.isGameOver()) playSound("win");

                // Re-sync visual board perfectly to handle captures/steals
                // (Captures happen instantly after sowing finishes)
                for(int i=0; i<14; i++) visualPits[i] = board.pits[i];
            }
        }

        // Dark Gray background
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();
        ourShader.setVec3("lightColor",  lightColor);
        ourShader.setVec3("lightPos",    lightPos);
        ourShader.setVec3("viewPos",     camera.Position);
        
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // 1. Draw Stage (Table)
        ourShader.setVec3("objectColor", tableColor);
        glm::mat4 model = glm::mat4(1.0f);
        ourShader.setMat4("model", model);
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // 2. Draw 3D Model Board
        ourShader.setVec3("objectColor", boardColor);
        model = glm::mat4(1.0f);
        model = glm::translate(model, boardTranslation);
        model = glm::scale(model, boardScale);
        model = glm::rotate(model, glm::radians(boardRotationX), glm::vec3(1.0f, 0.0f, 0.0f));
        ourShader.setMat4("model", model);
        boardModel.Draw(ourShader);

        // 2.5 Draw Pit Bases (Debug/Placement help)
        if (showPitBases) {
            ourShader.setVec3("objectColor", glm::vec3(1.0f, 0.0f, 0.0f)); // Red indicators
            for (int i = 0; i < 14; ++i) {
                glm::vec3 pos = getPitPosition(i, seedXOffset, seedGap, seedHeightOffset, seedRowOffset);

                model = glm::mat4(1.0f);
                model = glm::translate(model, pos);
                model = glm::scale(model, glm::vec3(0.6f)); // Radius indicator
                ourShader.setMat4("model", model);
                renderDisc();
            }
        }

        // 3. Draw Seeds (Scattered Spheres)
        // 3a. Draw Static Seeds (Based on visualPits)
        for (int i = 0; i < 14; ++i) {
            glm::vec3 pos = getPitPosition(i, seedXOffset, seedGap, seedHeightOffset, seedRowOffset);
            
            // --- NEW: Hover Logic Visual Feedback ---
            float t;
            bool isHovered = false;
            if (!isAnimating && i != 6 && i != 13) {
                 isHovered = raySphereIntersect(camera.Position, ray_wor, pos, 0.8f, t);
            }

            if (isHovered && board.pits[i] > 0) {
                 // Check if it's the valid player's turn to pick
                 if ((board.currentPlayer == 1 && i < 6) || (board.currentPlayer == 2 && i > 6))
                    ourShader.setVec3("objectColor", glm::vec3(1.0f, 1.0f, 0.0f)); // Highlight Yellow
                 else 
                    ourShader.setVec3("objectColor", seedColor); // No highlight if wrong player
            } else {
                 ourShader.setVec3("objectColor", seedColor);
            }
            // ----------------------------------------
            
            // Use visualPits instead of board.pits
            for (int s = 0; s < visualPits[i]; ++s) {
                model = glm::mat4(1.0f);
                
                // Deterministic pseudo-random placement
                float rAngle = (s * 137.5f);
                float rDist = 0.22f * std::sqrt((float)s);
                if (rDist > 0.50f) rDist = 0.50f; 
                
                float xOff = rDist * std::cos(glm::radians(rAngle));
                float zOff = rDist * std::sin(glm::radians(rAngle));
                float yOff = (s / 5) * 0.15f; 

                model = glm::translate(model, pos + glm::vec3(xOff, yOff, zOff));
                model = glm::scale(model, glm::vec3(0.20f)); 
                
                ourShader.setMat4("model", model);
                renderSphere();
            }
        }

        // 3b. Draw Moving Seeds
        if (isAnimating) {
            ourShader.setVec3("objectColor", seedColor); // Or make them brighter?
            for (const auto &anim : activeAnimations) {
                if (anim.delay > 0.0f || !anim.active) continue;

                // Parabolic Interpolation
                // Linear X/Z, Arc Y
                glm::vec3 currentPos = glm::mix(anim.startPos, anim.endPos, anim.progress);
                
                // Add Height: sin(0..pi) goes 0 -> 1 -> 0
                float heightFactor = std::sin(anim.progress * 3.14159f);
                currentPos.y += heightFactor * ARC_HEIGHT;

                model = glm::mat4(1.0f);
                model = glm::translate(model, currentPos);
                model = glm::scale(model, glm::vec3(0.20f));
                
                ourShader.setMat4("model", model);
                renderSphere();
            }
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    ma_engine_uninit(&audio_engine); // Cleanup Audio
    
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    
    // Toggle Cursor with TAB
    static bool tabPressed = false;
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
        if (!tabPressed) {
            cursorEnabled = !cursorEnabled;
            glfwSetInputMode(window, GLFW_CURSOR, cursorEnabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
            tabPressed = true;
        }
    } else {
        tabPressed = false;
    }

    // Camera move only in Fly Mode (Cursor Disabled)
    if (!cursorEnabled) {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn), ypos = static_cast<float>(yposIn);
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX, yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;
    
    // Camera rotate only in Fly Mode (Cursor Disabled)
    if (!cursorEnabled) {
        camera.ProcessMouseMovement(xoffset, yoffset);
    }
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {}
bool raySphereIntersect(glm::vec3 ray_origin, glm::vec3 ray_direction, glm::vec3 sphere_center, float sphere_radius, float &t) {
    glm::vec3 L = sphere_center - ray_origin;
    float tca = glm::dot(L, ray_direction);
    if (tca < 0) return false;
    float d2 = glm::dot(L, L) - tca * tca;
    if (d2 > sphere_radius * sphere_radius) return false;
    float thc = sqrt(sphere_radius * sphere_radius - d2);
    t = tca - thc;
    return true;
}