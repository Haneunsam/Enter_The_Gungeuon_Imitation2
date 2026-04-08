#pragma once
#include <SDL.h>
#include "Vector2D.h"

// ★ 수정: #include "Player.h"를 지우고 전방 선언을 사용해 
// "Player가 정의되지 않았습니다" 에러(순환 참조)를 완벽히 해결합니다.
class Player;

// ★ 3가지 아이템 종류 정의
enum class ItemType {
    AMMO,
    FULL_HEART,
    HALF_HEART
};

class Item {
public:
    // 생성자에서 아이템 종류(ItemType)를 추가로 받습니다.
    Item(SDL_Texture* tex, float x, float y, ItemType type);
    void Update(float deltaTime, Player* player);
    void Render(SDL_Renderer* ren);
    bool IsCollected() const { return isCollected; }
    void SetFocus(bool focus) { isFocus = focus; }
    Vector2D GetPosition() const { return position; }

private:
    SDL_Texture* texture;
    SDL_Rect srcRect;
    Vector2D position;
    int width, height;
    bool isCollected;
    bool isFocus = false; // 플레이어가 근처에 있는지 여부
    float floatTimer; // 위아래로 둥둥 떠다니는 효과용
    ItemType itemType; // ★ 현재 생성된 아이템의 종류

};