#pragma once
#include <SDL.h>
#include "Vector2D.h"

class InputManager {
public:
    // 싱글톤 인스턴스 반환 함수
    static InputManager* GetInstance() {
        if (s_Instance == nullptr) {
            s_Instance = new InputManager();
        }
        return s_Instance;
    }

    // 매 프레임 키보드/마우스 상태를 갱신
    void Listen();

    // 특정 키가 현재 눌려 있는지 확인
    bool GetKeyDown(SDL_Scancode key);
    // 직전 프레임에는 안 눌려 있다가 이번에 눌린 경우(무기 전환·장전 등)
    bool GetKeyPressed(SDL_Scancode key);

    // 마우스 관련 함수
    // 화면 좌표 반환. 월드 조준에 사용할 때는 호출자가 카메라 좌표를 더함.
    Vector2D GetMousePosition();
    bool GetMouseButtonDown(int buttonName); // 좌클릭, 우클릭 등

private:
    InputManager(); // 외부에서 new로 생성하지 못하게 막음
    static InputManager* s_Instance;

    static constexpr int KeyStateBytes = 512;
    const Uint8* keyStates;
    Uint8 prevKeyStates[KeyStateBytes];
};