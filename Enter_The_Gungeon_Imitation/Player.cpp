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

    // 무기 및 재장전 처리
    if (input->GetKeyPressed(SDL_SCANCODE_1)) SwitchWeapon(0);
    if (input->GetKeyPressed(SDL_SCANCODE_2)) SwitchWeapon(1);
    if (input->GetKeyPressed(SDL_SCANCODE_3)) SwitchWeapon(2);
    if (input->GetKeyPressed(SDL_SCANCODE_R) && equippedGun) equippedGun->TryBeginReload();
    if (equippedGun) equippedGun->UpdateReload();

    // 마우스 월드 좌표 보정
    Vector2D mousePos = input->GetMousePosition();
    mousePos.x += Game::camera.x;
    mousePos.y += Game::camera.y;

    // 피격 무적 해제 체크
    if (isHit && SDL_GetTicks() > hitStartTime + 1500) {
        isHit = false;
    }

    // -------------------------------------------------------------
    // 1. 구르기 발동 로직
    // -------------------------------------------------------------
    if (!isRolling && input->GetMouseButtonDown(SDL_BUTTON_RIGHT)) {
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
            rollDirection = mousePos - CalculateWorldCenter();
        }
        rollDirection.Normalize();

        // 방향 및 뒤구르기 애니메이션 설정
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
    // 2. 이동 및 구덩이 낙사 체크
    // -------------------------------------------------------------
    if (isRolling) {
        velocity = rollDirection * rollSpeed;
        if (SDL_GetTicks() > rollStartTime + rollDuration) {
            isRolling = false;
            isInvincible = false;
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

        // 일반 상태에서 구덩이 낙사 판정
        Vector2D center = CalculateWorldCenter();
        int col = (int)center.x / TILE_PIXEL;
        int row = (int)center.y / TILE_PIXEL;
        if (levelMap && levelMap->GetTileType(col, row) == 7) {
            TakeDamage(1);
            // 튕겨내기 (낙사 방지 물리)
            position.x -= velocity.x * deltaTime * 15.0f;
            position.y -= velocity.y * deltaTime * 15.0f;
        }

        // 조준 방향 업데이트
        float dx = mousePos.x - center.x;
        float dy = mousePos.y - center.y;
        double angle = atan2(dy, dx) * (180.0 / M_PI);
        if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
        else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
        else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
        else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }
    }

    // -------------------------------------------------------------
    // 3. 물리 및 애니메이션 최종 처리
    // -------------------------------------------------------------
    GameObject::Update(deltaTime);

    // 벽 충돌 해결 (isRolling 전달)
    if (levelMap) {
        levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, isRolling);
    }

    // 맵 경계 가두기
    if (position.x < 0) position.x = 0;
    if (position.y < 0) position.y = 0;
    if (position.x > ROOM_WIDTH - (width * GLOBAL_SCALE)) position.x = ROOM_WIDTH - (width * GLOBAL_SCALE);
    if (position.y > ROOM_HEIGHT - (height * GLOBAL_SCALE)) position.y = ROOM_HEIGHT - (height * GLOBAL_SCALE);

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;

    // 애니메이션 프레임 업데이트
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

    // -------------------------------------------------------------
    // 4. 총기 및 총알 업데이트
    // -------------------------------------------------------------
    Vector2D finalCenterPos = CalculateWorldCenter();
    if (equippedGun) equippedGun->UpdatePositionAndAngle(finalCenterPos, mousePos);

    if (!isRolling && equippedGun && input->GetMouseButtonDown(SDL_BUTTON_LEFT)) {
        const int rate = equippedGun->GetProfile().fireRateMs;

        // 연사 속도 체크
        if (SDL_GetTicks() > lastFireTime + static_cast<Uint32>(rate)) {
            // 탄약 소비 시도 (성공 시에만 발사)
            if (equippedGun->TryConsumeShot()) {

                // 1. 발사 방향 계산
                Vector2D shootDir = (mousePos - finalCenterPos).Normalized();

                // 2. ★ 총구 위치(muzzlePos) 계산 (정상 수치 25.0f로 조정)
                // 벽 판정을 줄였으므로, 너무 멀리 발사되지 않게 캐릭터와 가깝게 붙였습니다.
                float muzzleDist = 25.0f;
                Vector2D muzzlePos = finalCenterPos + (shootDir * muzzleDist);

                // 3. 총알 생성 (muzzlePos 위치에서 발사)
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

// ★ 새로운 스케일에 맞춘 플레이어 중심점을 계산하는 프라이빗 헬퍼 함수를 추가합니다.
Vector2D Player::CalculateWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2, position.y + (height * GLOBAL_SCALE) / 2);
}

void Player::Render(SDL_Renderer* ren) {
    // -------------------------------------------------------------
    // ★ 수정: 몸통과 총만 깜빡이게 하고, 총알은 무조건 그립니다.
    // -------------------------------------------------------------
    bool shouldVisible = true;
    if (isHit && (SDL_GetTicks() / 100) % 2 == 0) {
        shouldVisible = false;
    }

    // 플레이어 몸통과 총 그리기
    if (shouldVisible) {
        GameObject::Render(ren); // 몸통

        if (equippedGun && !isRolling) {
            equippedGun->Render(ren); // 총기
        }
    }

    // ★ 중요: 총알은 루프 밖(조건문 밖)에서 그려야 플레이어 무적 상태와 상관없이 계속 보입니다.
    for (auto b : bullets) {
        b->Render(ren);
    }
}

// 매개변수로 들어오는 damage 값이 8.0이든 20.0이든 무시합니다!
void Player::TakeDamage(int damage) {
    if (isHit || isRolling) return;

    hp -= 1;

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

    // 1. 탄약 텍스트 내용 생성
    std::string ammoText;
    const WeaponProfile& wp = equippedGun->GetProfile();

    if (wp.infiniteAmmo) {
        ammoText = (const char*)u8"∞ / ∞";
    }
    else {
        int current = equippedGun->GetAmmoInMag();
        int reserve = equippedGun->GetReserveAmmo();
        int maxRes = equippedGun->GetMaxReserve();

        ammoText = std::to_string(current) + " / " + std::to_string(reserve) + " (" + std::to_string(maxRes) + ")";

        // 재장전 중일 때 표시
        if (equippedGun->IsReloading()) {
            ammoText += " [Reloading...]";
        }
    }

    // 2. 텍스트 텍스처 생성 (★ Solid 대신 Blended를 쓰면 글씨가 엄청 선명하고 부드러워집니다!)
    int textW = 0, textH = 0;
    SDL_Texture* textTexture = nullptr;
    if (font) {
        SDL_Color textColor = { 255, 255, 255, 255 }; // 흰색 글씨

        // 텍스트 표면 생성
        SDL_Surface* textSurface = TTF_RenderUTF8_Blended(font, ammoText.c_str(), textColor);        if (textSurface) {
            textTexture = SDL_CreateTextureFromSurface(ren, textSurface);
            textW = textSurface->w; // 텍스트의 실제 가로 길이
            textH = textSurface->h; // 텍스트의 실제 세로 길이
            SDL_FreeSurface(textSurface);
        }
    }

    // -------------------------------------------------------------
    // ★ 3. UI 좌표 수학적 계산 (오른쪽 아래 끝)
    // -------------------------------------------------------------

    // Weapon::RenderUI 에서 4배 뻥튀기해서 그리므로 여기서도 4를 곱해줍니다.
    int uiGunW = wp.gunSrc.w * 4;
    int uiGunH = wp.gunSrc.h * 4;

    // 화면 오른쪽과 아래쪽에서 얼마나 띄울지 결정하는 여백(Margin)
    int marginX = 40;
    int marginY = 40;

    // [총기 위치 계산] 화면 가로 길이에서 무기 길이와 여백을 빼면 완벽한 오른쪽 정렬이 됩니다.
    int gunX = WINDOW_WIDTH - uiGunW - marginX;
    int gunY = WINDOW_HEIGHT - uiGunH - marginY;

    // 먼저 총기를 그립니다!
    equippedGun->RenderUI(ren, gunX, gunY);

    // [텍스트 위치 계산] 총기 바로 위 & 오른쪽 벽 정렬
    if (textTexture) {
        SDL_Rect textRect;
        // 글자 길이가 변해도 항상 오른쪽 벽(marginX)에 딱 맞게 정렬되도록 계산합니다.
        textRect.x = WINDOW_WIDTH - textW - marginX;

        // y좌표는 총기 시작점(gunY)에서 글자 높이(textH)와 간격(10)을 빼서 위로 올립니다.
        textRect.y = gunY - textH - 10;
        textRect.w = textW;
        textRect.h = textH;

        SDL_RenderCopy(ren, textTexture, nullptr, &textRect);

        // 다 쓴 텍스처는 메모리 누수를 막기 위해 반드시 파괴!
        SDL_DestroyTexture(textTexture);
    }
}