#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <unordered_set>

namespace Kanae {

class Input {
public:
    static void initialize(GLFWwindow* window);
    static void update();
    
    static bool isKeyPressed(int key);
    static bool isKeyJustPressed(int key);
    static bool isKeyJustReleased(int key);
    
    static bool isMouseButtonPressed(int button);
    static bool isMouseButtonJustPressed(int button);
    static bool isMouseButtonJustReleased(int button);
    
    static glm::vec2 getMousePosition();
    static glm::vec2 getMouseDelta();
    
    static void setCursorMode(int mode);
    
private:
    static GLFWwindow* s_window;
    static std::unordered_set<int> s_keysPressed;
    static std::unordered_set<int> s_keysJustPressed;
    static std::unordered_set<int> s_keysJustReleased;
    static std::unordered_set<int> s_mouseButtonsPressed;
    static std::unordered_set<int> s_mouseButtonsJustPressed;
    static std::unordered_set<int> s_mouseButtonsJustReleased;
    
    static glm::vec2 s_mousePosition;
    static glm::vec2 s_lastMousePosition;
    static glm::vec2 s_mouseDelta;
    static bool s_firstMouseUpdate;
    
    static void updateKeyState(int key);
    static void updateMouseButtonState(int button);
};

} // namespace Kanae