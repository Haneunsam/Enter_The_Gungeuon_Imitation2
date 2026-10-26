#include "Item.h"
#include "Game.h"
#include "Player.h"
#include "InputManager.h"
#include <cmath>
#include <iostream>

Item::Item(SDL_Texture* tex, float x, float y, ItemType type) {
    texture = tex;
    position = { x, y };
    itemType = type;
    isCollected = false;
    floatTimer = 0.0f;

    // Ui.png에서 아이템 종류별 스프라이트 영역 선택
    if (itemType == ItemType::AMMO) {
        srcRect = { 2, 19, 13, 16 };
        width = 13; height = 16;
    }
    else if (itemType == ItemType::FULL_HEART) {
        srcRect = { 0, 0, 15, 14 };
        width = 15; height = 14;
    }
    else if (itemType == ItemType::HALF_HEART) {
        srcRect = { 17, 0, 13, 14 };
        width = 13; height = 14;
    }
}

void Item::Update(float deltaTime, Player* player) {
    if (isCollected) return;

    // 둥둥 떠다니는 애니메이션
    floatTimer += deltaTime * 5.0f;
    float hoverOffset = std::sin(floatTimer) * 0.5f;
    position.y += hoverOffset;

    // 렌더링과 같은 3배 크기로 아이템 획득 범위 판정
    SDL_Rect itemHitbox = { (int)position.x, (int)position.y, width * 3, height * 3 };
    SDL_Rect playerHitbox = player->GetDestRect();

    if (SDL_HasIntersection(&playerHitbox, &itemHitbox)) {

        // 아이템과 겹친 상태에서 E 키를 새로 누르면 획득 처리
        if (InputManager::GetInstance()->GetKeyPressed(SDL_SCANCODE_E)) {

            if (itemType == ItemType::AMMO) {
                // 예비 탄약이 무한인 무기는 탄약 아이템을 소비하지 않음
                if (player->GetWeapon() && player->GetWeapon()->GetProfile().infiniteAmmo) {
                    std::cout << "기본 무기는 탄약을 먹을 필요가 없습니다!" << std::endl;
                }
                else {
                    player->FillAmmoToMax();
                    isCollected = true;
                    std::cout << "탄약 최대치까지 보충 완료!" << std::endl;
                }
            }
            else if (itemType == ItemType::FULL_HEART || itemType == ItemType::HALF_HEART) {
                int currentHp = player->GetHP();
                int maxHp = player->GetMaxHearts() * 2;

                // 체력이 부족할 때만 회복 아이템 소비
                if (currentHp < maxHp) {
                    int healAmount = (itemType == ItemType::FULL_HEART) ? 2 : 1;
                    player->Heal(healAmount); // 최대 체력을 넘지 않게 회복
                    isCollected = true;
                    std::cout << "체력 " << healAmount << " 회복 완료!" << std::endl;
                }
                else {
                    std::cout << "체력이 꽉 차서 먹을 수 없습니다!" << std::endl;
                }
            }
        }
    }
}

void Item::Render(SDL_Renderer* ren) {
    if (isCollected || !texture) return;

    SDL_Rect destRect = {
        (int)(position.x - Game::camera.x),
        (int)(position.y - Game::camera.y),
        width * 3,
        height * 3
    };

    // 가장 가까운 아이템에 가산 합성으로 외곽 강조 표시
    if (isFocus) {
        // 주변 네 방향에 가산 합성해 빛나는 외곽 표현
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);

        // 확대된 스프라이트 바깥으로 보이도록 5픽셀 오프셋 적용
        int thickness = 5;
        SDL_Rect outlineRect;

        outlineRect = { destRect.x, destRect.y - thickness, destRect.w, destRect.h };
        SDL_RenderCopy(ren, texture, &srcRect, &outlineRect);
        outlineRect = { destRect.x, destRect.y + thickness, destRect.w, destRect.h };
        SDL_RenderCopy(ren, texture, &srcRect, &outlineRect);
        outlineRect = { destRect.x - thickness, destRect.y, destRect.w, destRect.h };
        SDL_RenderCopy(ren, texture, &srcRect, &outlineRect);
        outlineRect = { destRect.x + thickness, destRect.y, destRect.w, destRect.h };
        SDL_RenderCopy(ren, texture, &srcRect, &outlineRect);


        // 공유 UI 텍스처의 다음 렌더링에 영향을 주지 않도록 일반 알파 합성으로 복구
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }

    // 본래 아이템 그리기
    SDL_RenderCopy(ren, texture, &srcRect, &destRect);
}