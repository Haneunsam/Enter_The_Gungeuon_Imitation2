#include "Define.h"
#include "Player.h"
#include "Map.h"
#include "InputManager.h"
#include "Game.h"
#include "WeaponConfig.h"
#include <iostream>
#include <string>

Player::Player(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y), levelMap(nullptr), weaponIndex(0)
{
    maxHearts = 3;
    hp = maxHearts * 2;
    isHit = false;
    hitStartTime = 0;
    speed = PLAYER_SPEED;
    isMoving = false;
    currentFrame = 0;
    frameTimer = SDL_GetTicks();
    width = 18; height = 20;

    // ★ 공포탄 초기화 (기본 2개 들고 시작)
    blanks = 2;
    blankSignal = false;
    uiTexture = nullptr;

    // UI 텍스처 로드
    SDL_Surface* uiSurf = IMG_Load("Ui.png");
    if (uiSurf) {
        uiTexture = SDL_CreateTextureFromSurface(ren, uiSurf);
        SDL_FreeSurface(uiSurf);
    }
    else {
        std::cout << "Ui.png 로드 실패!" << std::endl;
    }

    rollDistance = 220.0f;
    rollDuration = 9 * 60;
    rollSpeed = rollDistance / (rollDuration / 1000.0f);
    isRolling = false;
    isInvincible = false;
    lastRollEndTime = 0;

    currentFacing = Facing::SIDE;

    // 애니메이션 프레임 설정 (기존과 동일)
    for (int i = 0; i < 4; ++i) idleDownFrames.push_back({ 21 + (i * 18), 38, width, height });
    for (int i = 0; i < 6; ++i) walkDownFrames.push_back({ 21 + (i * 18), 176, width, height });
    for (int i = 0; i < 9; ++i) rollDownFrames.push_back({ 21 + (i * 18), 303, width, height });

    int idleUpStartY = 86;
    for (int i = 0; i < 4; ++i) idleUpFrames.push_back({ 21 + (i * 18), idleUpStartY, width, height });

    int walkUpStartY = 234;
    for (int i = 0; i < 6; ++i) walkUpFrames.push_back({ 21 + (i * 18), walkUpStartY, width, height });

    int rollingUpStartY = 358;
    for (int i = 0; i < 9; ++i) rollUpFrames.push_back({ 21 + (i * 18), rollingUpStartY, width, height });

    int idleSideStartY = 62;
    for (int i = 0; i < 4; ++i) idleSideFrames.push_back({ 21 + (i * 19), idleSideStartY, width, height });

    int walkSideStartY = 205;
    for (int i = 0; i < 6; ++i) walkSideFrames.push_back({ 21 + (i * 18), walkSideStartY, width, height });

    int rollingSideStratY = 329;
    for (int i = 0; i < 9; ++i) rollSideFrames.push_back({ 21 + (i * 20), rollingSideStratY, width, height });

    int  rollSideBackStartY = 385;
    for (int i = 0; i < 9; ++i) rollSideBackFrames.push_back({ 21 + (i * 20), rollSideBackStartY, width - 5, height });

    currentAnim = &idleDownFrames;
    srcRect = (*currentAnim)[0];

    pRenderer = ren;

    weapons.push_back(new Weapon(GetWeaponProfile(WeaponId::Default), ren));
    weapons.push_back(new Weapon(GetWeaponProfile(WeaponId::Rifle), ren));
    weapons.push_back(new Weapon(GetWeaponProfile(WeaponId::Plasma), ren));
    weaponIndex = 0;
    equippedGun = weapons[0];
    lastFireTime = 0;
}

Player::~Player() {
    for (Weapon* w : weapons) delete w;
    weapons.clear();
    equippedGun = nullptr;

    for (auto b : bullets) delete b;
    bullets.clear();

    if (uiTexture) SDL_DestroyTexture(uiTexture);
}

void Player::SwitchWeapon(size_t slotIndex) {
    if (slotIndex >= weapons.size()) return;
    weaponIndex = slotIndex;
    equippedGun = weapons[weaponIndex];
}

void Player::AddReserveAmmoToEquipped(int amount) {
    if (equippedGun) equippedGun->AddReserveAmmo(amount);
}

void Player::Update(float deltaTime) {
    velocity.x = 0;
    velocity.y = 0;
    isMoving = false;

    InputManager* input = InputManager::GetInstance();

    // 0. 입력 처리 (무기 교체 및 장전)
    if (input->GetKeyPressed(SDL_SCANCODE_1)) SwitchWeapon(0);
    if (input->GetKeyPressed(SDL_SCANCODE_2)) SwitchWeapon(1);
    if (input->GetKeyPressed(SDL_SCANCODE_3)) SwitchWeapon(2);
    if (input->GetKeyPressed(SDL_SCANCODE_R) && equippedGun) equippedGun->TryBeginReload();

    // =========================================================
    // ★ 공포탄 사용 로직 (Q 키)
    // =========================================================
    if (input->GetKeyPressed(SDL_SCANCODE_Q) && blanks > 0 && !isRolling && !IsDead()) {
        blanks--;
        blankSignal = true; // Game.cpp에게 총알을 지우라고 신호 보냄
        std::cout << "공포탄 사용! 남은 개수: " << blanks << std::endl;

        // (선택) 여기에 사운드 재생 코드를 넣으셔도 좋습니다.
    }

    if (equippedGun) equippedGun->UpdateReload();

    Vector2D mousePos = input->GetMousePosition();
    mousePos.x += Game::camera.x;
    mousePos.y += Game::camera.y;

    if (isHit && SDL_GetTicks() > hitStartTime + 1500) isHit = false;

    // 1. 구르기(Dodge Roll) 발동 로직 (기존 동일)
    if (!isRolling && input->GetMouseButtonDown(SDL_BUTTON_RIGHT)) {
        if (lastRollEndTime == 0 || SDL_GetTicks() > lastRollEndTime + 200) {
            isRolling = true;
            isInvincible = true;
            rollStartTime = SDL_GetTicks();
            currentFrame = 0;

            rollDirection = { 0, 0 };
            if (input->GetKeyDown(SDL_SCANCODE_W)) rollDirection.y = -1;
            if (input->GetKeyDown(SDL_SCANCODE_S)) rollDirection.y = 1;
            if (input->GetKeyDown(SDL_SCANCODE_A)) rollDirection.x = -1;
            if (input->GetKeyDown(SDL_SCANCODE_D)) rollDirection.x = 1;

            if (rollDirection.x == 0 && rollDirection.y == 0) {
                rollDirection = mousePos - GetWorldCenter();
            }
            rollDirection.Normalize();

            if (currentFacing == Facing::DOWN) currentAnim = &rollDownFrames;
            else if (currentFacing == Facing::UP) currentAnim = &rollUpFrames;
            else if (currentFacing == Facing::SIDE) {
                bool isAimingRight = (flip == SDL_FLIP_NONE);
                bool isRollingLeft = (rollDirection.x < 0);
                bool isRollingRight = (rollDirection.x > 0);

                if ((isAimingRight && isRollingLeft) || (!isAimingRight && isRollingRight)) {
                    currentAnim = &rollSideBackFrames;
                    flip = isAimingRight ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
                }
                else {
                    currentAnim = &rollSideFrames;
                }
            }
        }
    }

    // 2. 이동 및 물리 상태 처리 (기존 동일)
    if (isRolling) {
        velocity = rollDirection * rollSpeed;
        if (SDL_GetTicks() > rollStartTime + rollDuration) {
            isRolling = false;
            isInvincible = false;
            lastRollEndTime = SDL_GetTicks();
            if (mousePos.x - GetWorldCenter().x >= 0) flip = SDL_FLIP_NONE;
            else flip = SDL_FLIP_HORIZONTAL;
        }
    }
    else {
        if (input->GetKeyDown(SDL_SCANCODE_W)) velocity.y = -1;
        if (input->GetKeyDown(SDL_SCANCODE_S)) velocity.y = 1;
        if (input->GetKeyDown(SDL_SCANCODE_A)) velocity.x = -1;
        if (input->GetKeyDown(SDL_SCANCODE_D)) velocity.x = 1;

        if (velocity.x != 0 || velocity.y != 0) {
            isMoving = true;
            velocity.Normalize();
            velocity *= speed;
        }

        Vector2D center = GetWorldCenter();
        int col = (int)center.x / TILE_PIXEL;
        int row = (int)center.y / TILE_PIXEL;
        static Vector2D lastSafePos = position;

        if (levelMap) {
            if (levelMap->GetTileType(col, row) != 7) lastSafePos = position;
            else {
                TakeDamage(1);
                Vector2D diff = lastSafePos - position;
                if (diff.Length() > 2.0f) {
                    Vector2D escapeDir = diff.Normalized();
                    position.x += escapeDir.x * 400.0f * deltaTime;
                    position.y += escapeDir.y * 400.0f * deltaTime;
                }
                else position = lastSafePos;
            }
        }

        float dx = mousePos.x - center.x;
        float dy = mousePos.y - center.y;
        double angle = atan2(dy, dx) * (180.0 / M_PI);

        if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
        else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
        else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
        else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }
    }

    // 3. 물리 충돌 및 애니메이션 최종 처리 (기존 동일)
    GameObject::Update(deltaTime);

    if (levelMap) levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, isRolling);

    if (position.x < 0) position.x = 0;
    if (position.y < 0) position.y = 0;
    if (position.x > ROOM_WIDTH - (width * GLOBAL_SCALE)) position.x = ROOM_WIDTH - (width * GLOBAL_SCALE);
    if (position.y > ROOM_HEIGHT - (height * GLOBAL_SCALE)) position.y = ROOM_HEIGHT - (height * GLOBAL_SCALE);

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;

    if (!isRolling) {
        std::vector<SDL_Rect>* targetAnim = &idleDownFrames;
        switch (currentFacing) {
        case Facing::DOWN: targetAnim = isMoving ? &walkDownFrames : &idleDownFrames; break;
        case Facing::UP:   targetAnim = isMoving ? &walkUpFrames : &idleUpFrames; break;
        case Facing::SIDE: targetAnim = isMoving ? &walkSideFrames : &idleSideFrames; break;
        }
        if (currentAnim != targetAnim) { currentAnim = targetAnim; currentFrame = 0; }
    }

    int animDelay = isRolling ? 60 : 120;
    if (currentAnim->size() > 0 && SDL_GetTicks() > frameTimer + animDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }

    // 4. 무기 위치 업데이트 및 사격 (기존 동일)
    Vector2D finalCenterPos = GetWorldCenter();
    if (equippedGun) equippedGun->UpdatePositionAndAngle(finalCenterPos, mousePos);

    if (!isRolling && equippedGun && input->GetMouseButtonDown(SDL_BUTTON_LEFT)) {
        const int rate = equippedGun->GetProfile().fireRateMs;

        if (SDL_GetTicks() > lastFireTime + static_cast<Uint32>(rate)) {
            if (equippedGun->TryConsumeShot()) {
                Vector2D shootDir = (mousePos - finalCenterPos).Normalized();
                float muzzleDist = 25.0f;
                Vector2D muzzlePos = finalCenterPos + (shootDir * muzzleDist);

                Bullet* newBullet = new Bullet(pRenderer, muzzlePos.x, muzzlePos.y, shootDir, equippedGun->GetProfile());
                bullets.push_back(newBullet);
                lastFireTime = SDL_GetTicks();
            }
        }
    }

    for (auto it = bullets.begin(); it != bullets.end(); ) {
        (*it)->Update(deltaTime);
        Vector2D bPos = (*it)->GetPosition();

        if (levelMap && levelMap->IsBulletBlocked(bPos.x, bPos.y)) {
            delete* it; it = bullets.erase(it);
        }
        else if ((*it)->IsDead()) {
            delete* it; it = bullets.erase(it);
        }
        else { ++it; }
    }
}

Vector2D Player::GetWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
}

void Player::Render(SDL_Renderer* ren) {
    bool shouldVisible = true;
    if (isHit && (SDL_GetTicks() / 100) % 2 == 0) shouldVisible = false;

    if (shouldVisible) {
        int shadowCX = destRect.x - Game::camera.x + (destRect.w / 2);
        int shadowCY = destRect.y - Game::camera.y + destRect.h;
        int radiusX = (int)(destRect.w * 0.4f);
        int radiusY = (int)(radiusX * 0.4f);

        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 100);

        for (int dy = -radiusY; dy <= radiusY; ++dy) {
            int dx = (int)(radiusX * std::sqrt(1.0 - (dy * dy) / (float)(radiusY * radiusY)));
            SDL_RenderDrawLine(ren, shadowCX - dx, shadowCY + dy, shadowCX + dx, shadowCY + dy);
        }
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);

        GameObject::Render(ren);
        if (equippedGun && !isRolling) equippedGun->Render(ren);
    }

    for (auto b : bullets) b->Render(ren);
}

void Player::TakeDamage(int damage) {
    if (isHit || isRolling || isInvincible) return; // 무적 상태일 때도 방어

    hp -= damage;
    if (hp < 0) hp = 0;

    std::cout << "앗! 맞았다! 현재 HP: " << hp << std::endl;

    if (hp <= 0) std::cout << "Player GAME OVER!" << std::endl;
    else {
        isHit = true;
        hitStartTime = SDL_GetTicks();
    }
}

void Player::RenderUI(SDL_Renderer* ren, TTF_Font* font) {
    if (uiTexture) {
        // =========================================================
        // ★ 1. 체력(하트) UI 그리기
        // =========================================================
        for (int i = 0; i < maxHearts; ++i) {
            int uiWidth = 48; int uiHeight = 48;
            SDL_Rect destRect = { 20 + (i * 53), 20, uiWidth, uiHeight };
            SDL_Rect fullHeartRect = { 0, 0, 16, 16 };

            // 어두운 빈 하트 (배경)
            SDL_SetTextureColorMod(uiTexture, 80, 80, 80);
            SDL_RenderCopy(ren, uiTexture, &fullHeartRect, &destRect);
            SDL_SetTextureColorMod(uiTexture, 255, 255, 255);

            // 현재 체력에 맞게 채워진 하트 또는 반쪽 하트 덮어 그리기
            if (hp >= (i + 1) * 2) {
                SDL_RenderCopy(ren, uiTexture, &fullHeartRect, &destRect);
            }
            else if (hp == (i * 2) + 1) {
                SDL_Rect halfHeartRect = { 17, 0, 15, 16 };
                SDL_RenderCopy(ren, uiTexture, &halfHeartRect, &destRect);
            }
        }

        // =========================================================
        // ★ 2. 공포탄 UI 그리기 (체력바 바로 밑, X축 정렬)
        // =========================================================
        SDL_Rect blankSrc = { 3, 37, 12, 12 }; // Ui.png 에서의 위치
        int blankSize = (int)(12 * 3.5f);      // 화면에 그려질 크기
        int startX = 20;                       // ★ 하트의 시작 X좌표(20)와 동일하게 맞춤
        int startY = 75;                       // ★ 하트의 Y(20) + 높이(48) + 여백(7) = 75

        for (int i = 0; i < blanks; ++i) {
            SDL_Rect blankDest = { startX + i * (blankSize + 5), startY, blankSize, blankSize };
            SDL_RenderCopy(ren, uiTexture, &blankSrc, &blankDest);
        }
    }

    // =========================================================
    // ★ 3. 무기 및 총알 텍스트 UI 그리기
    // =========================================================
    if (!equippedGun) return;

    std::string ammoText;
    const WeaponProfile& wp = equippedGun->GetProfile();

    if (wp.infiniteAmmo) {
        int current = equippedGun->GetAmmoInMag();
        ammoText = std::to_string(current) + (const char*)u8" / ∞";
        if (equippedGun->IsReloading()) ammoText += " [Reloading...]";
    }
    else {
        int current = equippedGun->GetAmmoInMag();
        int reserve = equippedGun->GetReserveAmmo();
        int maxRes = equippedGun->GetMaxReserve();
        ammoText = std::to_string(current) + " / " + std::to_string(reserve) + " (" + std::to_string(maxRes) + ")";
        if (equippedGun->IsReloading()) ammoText += " [Reloading...]";
    }

    int textW = 0, textH = 0;
    SDL_Texture* textTexture = nullptr;
    if (font) {
        SDL_Color textColor = { 255, 255, 255, 255 };
        SDL_Surface* textSurface = TTF_RenderUTF8_Blended(font, ammoText.c_str(), textColor);
        if (textSurface) {
            textTexture = SDL_CreateTextureFromSurface(ren, textSurface);
            textW = textSurface->w;
            textH = textSurface->h;
            SDL_FreeSurface(textSurface);
        }
    }

    int uiGunW = wp.gunSrc.w * 4;
    int uiGunH = wp.gunSrc.h * 4;
    int marginX = 40;
    int marginY = 40;
    int gunX = WINDOW_WIDTH - uiGunW - marginX;
    int gunY = WINDOW_HEIGHT - uiGunH - marginY;

    equippedGun->RenderUI(ren, gunX, gunY);

    if (textTexture) {
        SDL_Rect textRect;
        textRect.x = WINDOW_WIDTH - textW - marginX;
        textRect.y = gunY - textH - 10;
        textRect.w = textW;
        textRect.h = textH;

        SDL_RenderCopy(ren, textTexture, nullptr, &textRect);
        SDL_DestroyTexture(textTexture);
    }
}

bool Player::BounceDuringRoll(Vector2D bounceDir) {
    if (isRolling) {
        Vector2D normBounce = bounceDir.Normalized();

        // 현재 구르는 방향과 튕겨나갈 방향의 내적(Dot Product)을 계산합니다.
        // 내적이 0 이하면 서로 마주보는(반대) 방향이라는 뜻입니다.
        // 즉, 이미 튕겨나가는 중이 아닐 때만 튕김 처리! (진동 및 통과 버그 방지)
        float dotProduct = (rollDirection.x * normBounce.x) + (rollDirection.y * normBounce.y);

        if (dotProduct <= 0.0f) {
            rollDirection = normBounce;

            // ★ 핵심: 적을 통과하지 않도록 위치를 강제로 뒤로 밀어내서 즉시 겹침 해결
            position.x += rollDirection.x * 1.0f;
            position.y += rollDirection.y * 1.0f;

            return true; // 성공적으로 타격하고 튕겨남!
        }
    }
    return false;
}
