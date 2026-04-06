#include "InputManager.h"
#include <cstring>

// 싱글톤 인스턴스 초기화
InputManager* InputManager::s_Instance = nullptr;

InputManager::InputManager() {
    keyStates = SDL_GetKeyboardState(nullptr);
    std::memset(prevKeyStates, 0, KeyStateBytes);
}

void InputManager::Listen() {
    if (keyStates) {
        std::memcpy(prevKeyStates, keyStates, KeyStateBytes);
    }
    SDL_PumpEvents();
    keyStates = SDL_GetKeyboardState(nullptr);
}

bool InputManager::GetKeyDown(SDL_Scancode key) {
    if (keyStates != nullptr) {
        return keyStates[key] == 1;
    }
    return false;
}

bool InputManager::GetKeyPressed(SDL_Scancode key) {
    if (key == SDL_SCANCODE_UNKNOWN || static_cast<int>(key) >= KeyStateBytes) return false;
    return keyStates && keyStates[key] && !prevKeyStates[key];
}

Vector2D InputManager::GetMousePosition() {
    int x, y;
    SDL_GetMouseState(&x, &y);
    return Vector2D((float)x, (float)y);
}

bool InputManager::GetMouseButtonDown(int buttonName) {
    int x, y;
    Uint32 mouseState = SDL_GetMouseState(&x, &y);

    // buttonName: SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT 등
    if (mouseState & SDL_BUTTON(buttonName)) {
        return true;
    }
    return false;
}