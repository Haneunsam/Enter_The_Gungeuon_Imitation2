#include "Item.h"
#include "Game.h"
#include "Player.h"       // ★ 실제 기능이 필요한 cpp 파일에서만 Player.h를 불러옵니다!
#include "InputManager.h" // E키 입력을 감지하기 위해 필요
#include <cmath>
#include <iostream>

Item::Item(SDL_Texture* tex, float x, float y, ItemType type) {
    texture = tex;
    position = { x, y };
    itemType = type;
    isCollected = false;
    floatTimer = 0.0f;

    // ★ 유저님이 계산하신 Ui.png 좌표와 크기를 종류별로 적용!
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

    // 1. 둥둥 떠다니는 애니메이션
    floatTimer += deltaTime * 5.0f;
    float hoverOffset = std::sin(floatTimer) * 0.5f;
    position.y += hoverOffset;

    // 2. 플레이어와 아이템 겹침 판정 (보기 좋게 3배 크기로 확대)
    SDL_Rect itemHitbox = { (int)position.x, (int)position.y, width * 3, height * 3 };
    SDL_Rect playerHitbox = player->GetDestRect();

    if (SDL_HasIntersection(&playerHitbox, &itemHitbox)) {

        // 3. ★ 아이템 위에서 'E' 키를 눌렀을 때만 발동!
        if (InputManager::GetInstance()->GetKeyPressed(SDL_SCANCODE_E)) {

            if (itemType == ItemType::AMMO) {
                // ★ 추가: 플레이어의 무기가 '예비 탄약 무한(기본 무기)'인지 체크합니다.
                // (만약 에러가 난다면 유저님의 Player 클래스에 맞춰 GetWeapon() 등의 함수명으로 바꿔주세요!)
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

                // ★ 체력이 꽉 차지 않았을 때만 먹을 수 있음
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

    // ★ 테두리 빛나는 효과 (Outline)
    if (isFocus) {
        // 1. 핵심! 겹칠수록 색을 더해서 밝게 만드는 ADD 블렌드 모드 켜기
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);

        // ★ 수정됨: 크기를 3배 키웠으므로, 밀어내는 거리도 최소 4 이상이어야 밖으로 보입니다!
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


        // 2. 다른 걸 그릴 때 에러가 안 나게 원래 모드(BLEND)로 무조건 복구!
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }

    // 본래 아이템 그리기
    SDL_RenderCopy(ren, texture, &srcRect, &destRect);
}