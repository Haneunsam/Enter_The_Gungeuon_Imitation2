#pragma once
#include <SDL.h>
#include "Vector2D.h"

// 헤더에서는 Player 포인터만 사용하므로 전방 선언으로 의존성 제한
class Player;

// 탄약·온전한 하트·반쪽 하트
enum class ItemType {
    AMMO,
    FULL_HEART,
    HALF_HEART
};

class Item {
public:
    // tex는 Game이 소유한 UI 텍스처를 빌려 사용하며 Item에서 해제하지 않음.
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
    bool isFocus = false; // 주변 아이템 중 가장 가까운 대상으로 선택되었는지 여부
    float floatTimer; // 위아래로 둥둥 떠다니는 효과용
    ItemType itemType; // 아이템 종류

};