#include "Input.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <iostream>

namespace Kanae {

GLFWwindow* Input::s_window = nullptr;
std::unordered_set<int> Input::s_keysPressed;
std::unordered_set<int> Input::s_keysJustPressed;
std::unordered_set<int> Input::s_keysJustReleased;
std::unordered_set<int> Input::s_mouseButtonsPressed;
std::unordered_set<int> Input::s_mouseButtonsJustPressed;
std::unordered_set<int> Input::s_mouseButtonsJustReleased;

glm::vec2 Input::s_mousePosition = glm::vec2(0.0f);
glm::vec2 Input::s_lastMousePosition = glm::vec2(0.0f);
glm::vec2 Input::s_mouseDelta = glm::vec2(0.0f);
bool Input::s_firstMouseUpdate = true;

void Input::initialize(GLFWwindow* window) {
    s_window = window;
    
    // Note: We don't set callbacks here anymore since ImGui handles them
    // We'll poll input directly instead to avoid conflicts
    
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    s_mousePosition = glm::vec2(xpos, ypos);
    s_lastMousePosition = s_mousePosition;
}

void Input::update() {
    s_keysJustPressed.clear();
    s_keysJustReleased.clear();
    s_mouseButtonsJustPressed.clear();
    s_mouseButtonsJustReleased.clear();
    
    // Update mouse position
    double xpos, ypos;
    glfwGetCursorPos(s_window, &xpos, &ypos);
    s_mousePosition = glm::vec2(xpos, ypos);
    
    s_mouseDelta = s_mousePosition - s_lastMousePosition;
    s_lastMousePosition = s_mousePosition;
    
    if (s_firstMouseUpdate) {
        s_mouseDelta = glm::vec2(0.0f);
        s_firstMouseUpdate = false;
    }
    
    // Poll common keys and mouse buttons
    updateKeyState(GLFW_KEY_W);
    updateKeyState(GLFW_KEY_A);
    updateKeyState(GLFW_KEY_S);
    updateKeyState(GLFW_KEY_D);
    updateKeyState(GLFW_KEY_Q);
    updateKeyState(GLFW_KEY_E);
    updateKeyState(GLFW_KEY_ESCAPE);
    updateKeyState(GLFW_KEY_F11);
    
    updateMouseButtonState(GLFW_MOUSE_BUTTON_RIGHT);
    updateMouseButtonState(GLFW_MOUSE_BUTTON_LEFT);
}

bool Input::isKeyPressed(int key) {
    return s_keysPressed.find(key) != s_keysPressed.end();
}

bool Input::isKeyJustPressed(int key) {
    return s_keysJustPressed.find(key) != s_keysJustPressed.end();
}

bool Input::isKeyJustReleased(int key) {
    return s_keysJustReleased.find(key) != s_keysJustReleased.end();
}

bool Input::isMouseButtonPressed(int button) {
    return s_mouseButtonsPressed.find(button) != s_mouseButtonsPressed.end();
}

bool Input::isMouseButtonJustPressed(int button) {
    return s_mouseButtonsJustPressed.find(button) != s_mouseButtonsJustPressed.end();
}

bool Input::isMouseButtonJustReleased(int button) {
    return s_mouseButtonsJustReleased.find(button) != s_mouseButtonsJustReleased.end();
}

glm::vec2 Input::getMousePosition() {
    return s_mousePosition;
}

glm::vec2 Input::getMouseDelta() {
    return s_mouseDelta;
}

void Input::setCursorMode(int mode) {
    if (s_window) {
        glfwSetInputMode(s_window, GLFW_CURSOR, mode);
    }
}

void Input::updateKeyState(int key) {
    if (!s_window) return;
    
    int state = glfwGetKey(s_window, key);
    bool wasPressed = s_keysPressed.find(key) != s_keysPressed.end();
    bool isPressed = (state == GLFW_PRESS);
    
    if (isPressed && !wasPressed) {
        s_keysPressed.insert(key);
        s_keysJustPressed.insert(key);
        
        // Handle F11 fullscreen toggle
        if (key == GLFW_KEY_F11) {
            if (glfwGetWindowMonitor(s_window) == nullptr) {
                GLFWmonitor* monitor = glfwGetPrimaryMonitor();
                const GLFWvidmode* mode = glfwGetVideoMode(monitor);
                glfwSetWindowMonitor(s_window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
            } else {
                glfwSetWindowMonitor(s_window, nullptr, 100, 100, 1920, 1080, 0);
            }
        }
    } else if (!isPressed && wasPressed) {
        s_keysPressed.erase(key);
        s_keysJustReleased.insert(key);
    }
}

void Input::updateMouseButtonState(int button) {
    if (!s_window) return;
    
    int state = glfwGetMouseButton(s_window, button);
    bool wasPressed = s_mouseButtonsPressed.find(button) != s_mouseButtonsPressed.end();
    bool isPressed = (state == GLFW_PRESS);
    
    if (isPressed && !wasPressed) {
        s_mouseButtonsPressed.insert(button);
        s_mouseButtonsJustPressed.insert(button);
    } else if (!isPressed && wasPressed) {
        s_mouseButtonsPressed.erase(button);
        s_mouseButtonsJustReleased.insert(button);
    }
}

} // namespace Kanae