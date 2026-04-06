#include "Define.h"
#include "Player.h"
#include "Map.h"
#include "InputManager.h"
#include "Game.h"
#include "WeaponConfig.h"
#include <iostream>

Player::Player(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y), levelMap(nullptr), weaponIndex(0)
{

    maxHearts = 3;             // ★ 기본 하트 틀은 3개
    hp = maxHearts * 2;        // ★ 따라서 기본 체력은 6!
    isHit = false;
    hitStartTime = 0;
    speed = PLAYER_SPEED;
    isMoving = false;
    currentFrame = 0;
    frameTimer = SDL_GetTicks();
    width = 18; height = 20;

    // ★ 추가된 구르기 고정 거리 수학 계산 ★
    rollDistance = PLAYER_ROLL_DISTANCE; // 목표: 구를 때 무조건 180픽셀을 이동한다!

    // 9프레임을 장당 60ms 속도로 재생 (조금 더 빠릿한 건전 느낌) = 총 540ms
    rollDuration = 9 * 60;

    // 속도 = 거리 / 시간(초) -> 애니메이션이 끝나는 순간 정확히 180픽셀에 도착함
    rollSpeed = rollDistance / (rollDuration / 1000.0f);

    isRolling = false;
    isInvincible = false;

    // 기본 바라보는 방향 설정(왼쪽)
    currentFacing = Facing::SIDE;
    //아래 대기
    for (int i = 0; i < 4; ++i) idleDownFrames.push_back({ 21 + (i * 18), 38, width, height });
    //아래 걷기
    for (int i = 0; i < 6; ++i) walkDownFrames.push_back({ 21 + (i * 18), 176, width, height });
    //아래 구르기
    for (int i = 0; i < 9; ++i) rollDownFrames.push_back({ 21 + (i * 18), 303, width, height });

    // -------------------------------------------------------------
    // [1. 뒷모습 (UP) 애니메이션]
    // -------------------------------------------------------------
    // 뒷모습 대기
    int idleUpStartY = 86; 
    for (int i = 0; i < 4; ++i) { idleUpFrames.push_back({ 21 + (i * 18), idleUpStartY, width, height }); }

    // 뒷모습 걷기
    int walkUpStartY = 234; 
    for (int i = 0; i < 6; ++i) { walkUpFrames.push_back({ 21 + (i * 18), walkUpStartY, width, height }); }

    // 뒷모습 구르기
    int rollingUpStartY = 358;
    for (int i = 0; i < 9; ++i) { rollUpFrames.push_back({ 21 + (i * 18), rollingUpStartY, width, height }); }


    // -------------------------------------------------------------
    // [2. 옆모습 (SIDE) 애니메이션]
    // -------------------------------------------------------------
    // 옆모습 대기
    int idleSideStartY = 62;
    for (int i = 0; i < 4; ++i) {
        idleSideFrames.push_back({ 21 + (i * 19), idleSideStartY, width, height });
    }

    // 옆모습 걷기
    int walkSideStartY = 205;
    for (int i = 0; i < 6; ++i) {
        walkSideFrames.push_back({ 21 + (i * 18), walkSideStartY, width, height });
    }

    // 옆모습 구르기
    int rollingSideStratY = 329;
    for (int i = 0; i < 9; ++i) {
        rollSideFrames.push_back({ 21 + (i * 20), rollingSideStratY, width, height });
    }

    // ★ 추가: 옆면 뒷구르기 애니메이션 좌표 양식 ★
    int  rollSideBackStartY = 385;
    for (int i = 0; i < 9; ++i) {
        rollSideBackFrames.push_back({ 21 + (i * 20), rollSideBackStartY, width-5, height });
    }
   // 시작할 때 재생할 애니메이션 지정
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
    // 메모리 누수 방지: 플레이어가 죽을 때 남은 총알들도 싹 지워줍니다.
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
    if (input->GetKeyPressed(SDL_SCANCODE_1)) SwitchWeapon(0);
    if (input->GetKeyPressed(SDL_SCANCODE_2)) SwitchWeapon(1);
    if (input->GetKeyPressed(SDL_SCANCODE_3)) SwitchWeapon(2);
    if (input->GetKeyPressed(SDL_SCANCODE_R) && equippedGun) equippedGun->TryBeginReload();
    if (equippedGun) equippedGun->UpdateReload();

    // 함수 시작하자마자 마우스를 '월드 좌표'로 단 한 번만 보정합니다!
    Vector2D mousePos = input->GetMousePosition();
    mousePos.x += Game::camera.x;
    mousePos.y += Game::camera.y;

    // ★ 추가: 피격 후 1.5초(1500ms)가 지나면 무적 상태 해제!
    if (isHit && SDL_GetTicks() > hitStartTime + 1500) {
        isHit = false; 
    }

    // -------------------------------------------------------------
    // 1. 구르기 발동 (로직 유지)
    // -------------------------------------------------------------
    if (!isRolling && input->GetMouseButtonDown(SDL_BUTTON_RIGHT)) {
        isRolling = true;
        isInvincible = true;
        rollStartTime = SDL_GetTicks();
        currentFrame = 0;

        if (input->GetKeyDown(SDL_SCANCODE_W)) rollDirection.y = -1;
        if (input->GetKeyDown(SDL_SCANCODE_S)) rollDirection.y = 1;
        if (input->GetKeyDown(SDL_SCANCODE_A)) rollDirection.x = -1;
        if (input->GetKeyDown(SDL_SCANCODE_D)) rollDirection.x = 1;

        if (rollDirection.x == 0 && rollDirection.y == 0) {
            // ★ 수정: 새로운 스케일에 맞춘 중심점 계산 함수를 아래에서 정의하여 사용합니다.
            // finalCenterPos = CalculateWorldCenter();
            // rollDirection = mousePos - finalCenterPos;
            rollDirection = mousePos - CalculateWorldCenter();
        }
        rollDirection.Normalize();

        if (currentFacing == Facing::DOWN) { currentAnim = &rollDownFrames; }
        else if (currentFacing == Facing::UP) { currentAnim = &rollUpFrames; }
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

    // -------------------------------------------------------------
    // 2. 이동 물리 로직 및 구르기 종료 (로직 유지)
    // -------------------------------------------------------------
    if (isRolling) {
        velocity = rollDirection * rollSpeed;

        if (SDL_GetTicks() > rollStartTime + rollDuration) {
            isRolling = false;
            isInvincible = false;
            rollDirection.x = 0; rollDirection.y = 0;

            // ★ 보정된 mousePos를 그대로 사용!
            if (mousePos.x - CalculateWorldCenter().x >= 0) flip = SDL_FLIP_NONE;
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

        // ★ 보정된 mousePos를 그대로 사용!
        Vector2D currentCenter = CalculateWorldCenter();
        float dx = mousePos.x - currentCenter.x;
        float dy = mousePos.y - currentCenter.y;
        double angle = atan2(dy, dx) * (180.0 / M_PI);

        if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
        else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
        else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
        else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }
    }

    // -------------------------------------------------------------
    // 3. 걷기/대기 애니메이션 및 타이머 (로직 유지)
    // -------------------------------------------------------------
    if (!isRolling) {
        std::vector<SDL_Rect>* targetAnim = &idleDownFrames;

        switch (currentFacing) {
        case Facing::DOWN: targetAnim = isMoving ? &walkDownFrames : &idleDownFrames; break;
        case Facing::UP:   targetAnim = isMoving ? &walkUpFrames : &idleUpFrames; break;
        case Facing::SIDE: targetAnim = isMoving ? &walkSideFrames : &idleSideFrames; break;
        }

        if (currentAnim != targetAnim) {
            currentAnim = targetAnim;
            currentFrame = 0;
        }
    }

    int animDelay = isRolling ? 60 : 120;
    if (currentAnim->size() > 0 && SDL_GetTicks() > frameTimer + animDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }

    // -------------------------------------------------------------
    // 4. 물리 업데이트 및 총기/총알 처리 (핵심 수정)
    // -------------------------------------------------------------
    GameObject::Update(deltaTime);

    // ② 방 경계 밖이면 Define.h 기준으로 가둡니다.
    if (position.x < 0) position.x = 0;
    if (position.y < 0) position.y = 0;
    if (position.x > ROOM_WIDTH - (width * GLOBAL_SCALE)) position.x = ROOM_WIDTH - (width * GLOBAL_SCALE);
    if (position.y > ROOM_HEIGHT - (height * GLOBAL_SCALE)) position.y = ROOM_HEIGHT - (height * GLOBAL_SCALE);

    if (levelMap) {
        levelMap->ResolveEntityWallCollisions(position.x, position.y,
            width * GLOBAL_SCALE, height * GLOBAL_SCALE);
    }

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;

    // ★ 버그 해결: 모든 이동과 가두기가 끝난 '진짜 최종 중심점'을 새로 계산합니다!
    Vector2D finalCenterPos = CalculateWorldCenter();

    if (equippedGun) {
        equippedGun->UpdatePositionAndAngle(finalCenterPos, mousePos);
    }

    // ⑤ 총알 발사 (무기별 연사·탄약·재장전)
    if (!isRolling && equippedGun && input->GetMouseButtonDown(SDL_BUTTON_LEFT)) {
        const int rate = equippedGun->GetProfile().fireRateMs;
        if (SDL_GetTicks() > lastFireTime + static_cast<Uint32>(rate)) {
            if (equippedGun->TryConsumeShot()) {
                Vector2D shootDir = mousePos - finalCenterPos;
                Bullet* newBullet = new Bullet(pRenderer, finalCenterPos.x, finalCenterPos.y, shootDir, equippedGun->GetProfile());
                bullets.push_back(newBullet);
                lastFireTime = SDL_GetTicks();
            }
        }
    }

    for (auto it = bullets.begin(); it != bullets.end(); ) {
        (*it)->Update(deltaTime);
        if ((*it)->IsDead()) {
            delete* it;
            it = bullets.erase(it);
        }
        else {
            ++it;
        }
    }
}

// ★ 새로운 스케일에 맞춘 플레이어 중심점을 계산하는 프라이빗 헬퍼 함수를 추가합니다.
Vector2D Player::CalculateWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2, position.y + (height * GLOBAL_SCALE) / 2);
}

void Player::Render(SDL_Renderer* ren) {

    // -------------------------------------------------------------
    // ★ 추가: 무적 상태(isHit)일 때 0.1초 간격으로 투명해졌다 보였다(깜빡임) 합니다.
    // -------------------------------------------------------------
    if (isHit && (SDL_GetTicks() / 100) % 2 == 0) {
        return; // 이번 프레임은 플레이어를 그리지 않고 넘깁니다! (깜빡임 효과)
    }

    GameObject::Render(ren); // 자기 몸통 그리기

    // 구르고 있지 않을 때만 총을 그립니다.
    if (equippedGun && !isRolling) {
        equippedGun->Render(ren);
    }

    // 내가 쏜 총알들 그리기
    for (auto b : bullets) {
        b->Render(ren);
    }
}

void Player::TakeDamage(int damage) {
    // 1. 무적(isHit)이거나 구르는(isRolling) 중이면 여기서 함수가 끝납니다! (데미지 무시)
    if (isHit || isRolling) return;

    // 2. 위 방어막을 무사히 통과했다면 진짜로 맞은 겁니다.
    hp -= damage;

    // ★ 진짜로 체력이 깎였을 때만 콘솔에 띄웁니다!
    std::cout << "앗! 맞았다! 현재 HP: " << hp << std::endl;

    if (hp <= 0) {
        std::cout << "Player GAME OVER!" << std::endl;
    }
    else {
        isHit = true; // 무적 상태 돌입!
        hitStartTime = SDL_GetTicks();
    }
}