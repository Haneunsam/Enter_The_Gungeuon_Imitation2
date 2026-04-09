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

    // ★ 구르기 관련 변수 초기화
    rollDistance = 220.0f;
    rollDuration = 9 * 60;
    rollSpeed = rollDistance / (rollDuration / 1000.0f);
    isRolling = false;
    isInvincible = false;
    lastRollEndTime = 0; // ★ 게임 시작 시 바로 구를 수 있게 0으로 초기화

    currentFacing = Facing::SIDE;

    //아래 대기
    for (int i = 0; i < 4; ++i) idleDownFrames.push_back({ 21 + (i * 18), 38, width, height });
    //아래 걷기
    for (int i = 0; i < 6; ++i) walkDownFrames.push_back({ 21 + (i * 18), 176, width, height });
    //아래 구르기
    for (int i = 0; i < 9; ++i) rollDownFrames.push_back({ 21 + (i * 18), 303, width, height });

    int idleUpStartY = 86;
    for (int i = 0; i < 4; ++i) { idleUpFrames.push_back({ 21 + (i * 18), idleUpStartY, width, height }); }

    int walkUpStartY = 234;
    for (int i = 0; i < 6; ++i) { walkUpFrames.push_back({ 21 + (i * 18), walkUpStartY, width, height }); }

    int rollingUpStartY = 358;
    for (int i = 0; i < 9; ++i) { rollUpFrames.push_back({ 21 + (i * 18), rollingUpStartY, width, height }); }

    int idleSideStartY = 62;
    for (int i = 0; i < 4; ++i) {
        idleSideFrames.push_back({ 21 + (i * 19), idleSideStartY, width, height });
    }

    int walkSideStartY = 205;
    for (int i = 0; i < 6; ++i) {
        walkSideFrames.push_back({ 21 + (i * 18), walkSideStartY, width, height });
    }

    int rollingSideStratY = 329;
    for (int i = 0; i < 9; ++i) {
        rollSideFrames.push_back({ 21 + (i * 20), rollingSideStratY, width, height });
    }

    int  rollSideBackStartY = 385;
    for (int i = 0; i < 9; ++i) {
        rollSideBackFrames.push_back({ 21 + (i * 20), rollSideBackStartY, width - 5, height });
    }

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
    for (Weapon* w : weapons) {
        delete w;
    }
    weapons.clear();
    equippedGun = nullptr;

    for (auto b : bullets) {
        delete b;
    }
    bullets.clear();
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

    // -------------------------------------------------------------
    // 0. 입력 처리 (무기 교체 및 장전)
    // -------------------------------------------------------------
    if (input->GetKeyPressed(SDL_SCANCODE_1)) SwitchWeapon(0);
    if (input->GetKeyPressed(SDL_SCANCODE_2)) SwitchWeapon(1);
    if (input->GetKeyPressed(SDL_SCANCODE_3)) SwitchWeapon(2);
    if (input->GetKeyPressed(SDL_SCANCODE_R) && equippedGun) equippedGun->TryBeginReload();

    if (equippedGun) equippedGun->UpdateReload();

    // 마우스 월드 좌표 계산 (카메라 오프셋 적용)
    Vector2D mousePos = input->GetMousePosition();
    mousePos.x += Game::camera.x;
    mousePos.y += Game::camera.y;

    // 무적 시간(피격 시) 해제 체크
    if (isHit && SDL_GetTicks() > hitStartTime + 1500) {
        isHit = false;
    }

    // -------------------------------------------------------------
    // 1. 구르기(Dodge Roll) 발동 로직
    // -------------------------------------------------------------
    if (!isRolling && input->GetMouseButtonDown(SDL_BUTTON_RIGHT)) {
        // 마지막 구르기 종료 후 200ms(0.2초) 쿨타임 (유저님 설정값 유지)
        if (lastRollEndTime == 0 || SDL_GetTicks() > lastRollEndTime + 200) {
            isRolling = true;
            isInvincible = true;
            rollStartTime = SDL_GetTicks();
            currentFrame = 0;

            // 구르기 방향 결정 (WASD 입력 우선, 없으면 마우스 방향)
            rollDirection = { 0, 0 };
            if (input->GetKeyDown(SDL_SCANCODE_W)) rollDirection.y = -1;
            if (input->GetKeyDown(SDL_SCANCODE_S)) rollDirection.y = 1;
            if (input->GetKeyDown(SDL_SCANCODE_A)) rollDirection.x = -1;
            if (input->GetKeyDown(SDL_SCANCODE_D)) rollDirection.x = 1;

            if (rollDirection.x == 0 && rollDirection.y == 0) {
                rollDirection = mousePos - GetWorldCenter(); // GetWorldCenter로 통일
            }
            rollDirection.Normalize();

            // 방향에 따른 구르기 애니메이션 설정
            if (currentFacing == Facing::DOWN) {
                currentAnim = &rollDownFrames;
            }
            else if (currentFacing == Facing::UP) {
                currentAnim = &rollUpFrames;
            }
            else if (currentFacing == Facing::SIDE) {
                bool isAimingRight = (flip == SDL_FLIP_NONE);
                bool isRollingLeft = (rollDirection.x < 0);
                bool isRollingRight = (rollDirection.x > 0);

                // 역방향 구르기(뒷구르기) 판정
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

    // -------------------------------------------------------------
    // 2. 이동 및 물리 상태 처리
    // -------------------------------------------------------------
    if (isRolling) {
        // 구르는 중에는 정해진 방향과 속도로 강제 이동
        velocity = rollDirection * rollSpeed;

        if (SDL_GetTicks() > rollStartTime + rollDuration) {
            isRolling = false;
            isInvincible = false;
            lastRollEndTime = SDL_GetTicks(); // 쿨타임 시작

            // 구르기 종료 후 다시 마우스 방향 바라보기
            if (mousePos.x - GetWorldCenter().x >= 0) flip = SDL_FLIP_NONE;
            else flip = SDL_FLIP_HORIZONTAL;
        }
    }
    else {
        // 일반 이동 (WASD)
        if (input->GetKeyDown(SDL_SCANCODE_W)) velocity.y = -1;
        if (input->GetKeyDown(SDL_SCANCODE_S)) velocity.y = 1;
        if (input->GetKeyDown(SDL_SCANCODE_A)) velocity.x = -1;
        if (input->GetKeyDown(SDL_SCANCODE_D)) velocity.x = 1;

        if (velocity.x != 0 || velocity.y != 0) {
            isMoving = true;
            velocity.Normalize();
            velocity *= speed;
        }

        // --- 구덩이(Pit) 낙사 체크 ---
        Vector2D center = GetWorldCenter();
        int col = (int)center.x / TILE_PIXEL;
        int row = (int)center.y / TILE_PIXEL;

        static Vector2D lastSafePos = position;

        if (levelMap) {
            if (levelMap->GetTileType(col, row) != 7) {
                lastSafePos = position; // 안전한 땅 기록
            }
            else {
                // 구덩이에 빠졌을 때: 데미지 입고 튕겨나가기
                TakeDamage(1);
                Vector2D diff = lastSafePos - position;
                if (diff.Length() > 2.0f) {
                    Vector2D escapeDir = diff.Normalized();
                    position.x += escapeDir.x * 400.0f * deltaTime;
                    position.y += escapeDir.y * 400.0f * deltaTime;
                }
                else {
                    position = lastSafePos;
                }
            }
        }

        // 바라보는 방향 업데이트 (마우스 기준)
        float dx = mousePos.x - center.x;
        float dy = mousePos.y - center.y;
        double angle = atan2(dy, dx) * (180.0 / M_PI);

        if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
        else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
        else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
        else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }
    }

    // -------------------------------------------------------------
    // 3. 물리 충돌 및 애니메이션 최종 처리
    // -------------------------------------------------------------
    // 위치 적분 (position += velocity * deltaTime)
    GameObject::Update(deltaTime);

    // 벽 충돌 처리 (구르는 중에는 구덩이 통과 가능하도록 isRolling 전달)
    if (levelMap) {
        levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, isRolling);
    }

    // 맵 경계 제한
    if (position.x < 0) position.x = 0;
    if (position.y < 0) position.y = 0;
    if (position.x > ROOM_WIDTH - (width * GLOBAL_SCALE)) position.x = ROOM_WIDTH - (width * GLOBAL_SCALE);
    if (position.y > ROOM_HEIGHT - (height * GLOBAL_SCALE)) position.y = ROOM_HEIGHT - (height * GLOBAL_SCALE);

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;

    // 애니메이션 상태 결정
    if (!isRolling) {
        std::vector<SDL_Rect>* targetAnim = &idleDownFrames;
        switch (currentFacing) {
        case Facing::DOWN: targetAnim = isMoving ? &walkDownFrames : &idleDownFrames; break;
        case Facing::UP:   targetAnim = isMoving ? &walkUpFrames : &idleUpFrames; break;
        case Facing::SIDE: targetAnim = isMoving ? &walkSideFrames : &idleSideFrames; break;
        }
        if (currentAnim != targetAnim) { currentAnim = targetAnim; currentFrame = 0; }
    }

    // 프레임 진행
    int animDelay = isRolling ? 60 : 120;
    if (currentAnim->size() > 0 && SDL_GetTicks() > frameTimer + animDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }

    // -------------------------------------------------------------
    // 4. 무기 위치 업데이트 및 사격
    // -------------------------------------------------------------
    Vector2D finalCenterPos = GetWorldCenter();
    if (equippedGun) {
        equippedGun->UpdatePositionAndAngle(finalCenterPos, mousePos);
    }

    // 사격 로직 (구르는 중에는 발사 불가)
    if (!isRolling && equippedGun && input->GetMouseButtonDown(SDL_BUTTON_LEFT)) {
        const int rate = equippedGun->GetProfile().fireRateMs;

        if (SDL_GetTicks() > lastFireTime + static_cast<Uint32>(rate)) {
            if (equippedGun->TryConsumeShot()) {
                Vector2D shootDir = (mousePos - finalCenterPos).Normalized();

                // 총구 위치 보정 (약간 앞에서 발사)
                float muzzleDist = 25.0f;
                Vector2D muzzlePos = finalCenterPos + (shootDir * muzzleDist);

                // 총알 생성 및 리스트 추가
                Bullet* newBullet = new Bullet(pRenderer, muzzlePos.x, muzzlePos.y, shootDir, equippedGun->GetProfile());
                bullets.push_back(newBullet);

                lastFireTime = SDL_GetTicks();
            }
        }
    }

    // 플레이어가 쏜 총알들 업데이트 및 자체 수명/벽 충돌 체크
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
    if (isHit && (SDL_GetTicks() / 100) % 2 == 0) {
        shouldVisible = false;
    }

    if (shouldVisible) {
        GameObject::Render(ren);
        if (equippedGun && !isRolling) {
            equippedGun->Render(ren);
        }
    }

    for (auto b : bullets) {
        b->Render(ren);
    }
}

void Player::TakeDamage(int damage) {
    if (isHit || isRolling) return;

    hp -= damage;
    if (hp < 0) hp = 0;

    std::cout << "앗! 맞았다! 현재 HP: " << hp << std::endl;

    if (hp <= 0) {
        std::cout << "Player GAME OVER!" << std::endl;
    }
    else {
        isHit = true;
        hitStartTime = SDL_GetTicks();
    }
}

void Player::RenderUI(SDL_Renderer* ren, TTF_Font* font) {
    if (!equippedGun) return;

    std::string ammoText;
    const WeaponProfile& wp = equippedGun->GetProfile();

    if (wp.infiniteAmmo) {
        // ★ 수정: 현재 탄창 안의 총알 갯수를 가져오고, 예비 탄약 쪽에만 무한(∞)을 표시합니다!
        int current = equippedGun->GetAmmoInMag();
        ammoText = std::to_string(current) + (const char*)u8" / ∞";

        // 기본 무기도 장전 중일 때는 표시
        if (equippedGun->IsReloading()) {
            ammoText += " [Reloading...]";
        }
    }
    else {
        int current = equippedGun->GetAmmoInMag();
        int reserve = equippedGun->GetReserveAmmo();
        int maxRes = equippedGun->GetMaxReserve();

        ammoText = std::to_string(current) + " / " + std::to_string(reserve) + " (" + std::to_string(maxRes) + ")";

        if (equippedGun->IsReloading()) {
            ammoText += " [Reloading...]";
        }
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

