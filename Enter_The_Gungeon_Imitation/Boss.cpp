#include "Boss.h"
#include "Define.h"
#include "Game.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

Boss::Boss(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y, 0, 152, 239), levelMap(nullptr), pRenderer(ren)
{
    hp = 1000; //2000;
    maxHp = hp;
    speed = PLAYER_SPEED * 0.6f;
    width = 36;
    height = 58;

    currentPattern = BossPattern::COOLDOWN;
    lastPatternTime = SDL_GetTicks();
    stateTimer = SDL_GetTicks(); // ★ 태어났을 때도 1초 멈춰있도록 타이머 시작

    burstShotsFired = 0;
    lastFireTime = 0;
    isDashing = false;

    bossWeaponProfile = GetWeaponProfile(WeaponId::Bullet_Kins_Gun);
    bossWeaponProfile.damage = 1.0f;
    bossWeaponProfile.bulletSpeed = 300.0f;

    flip = SDL_FLIP_NONE;
    animDelay = 150;

    // 1. 대기 (Idle)
    for (int i = 0; i < 4; i++) idleFrontFrames.push_back({ 5 + (i * 28), 324, 24, 39 });
    for (int i = 0; i < 4; i++) idleUpRightFrames.push_back({ 142 + (i * 28), 324, 24, 39 });

    // 2. 걷기 (Walk)
    std::vector<std::vector<int>> walkDownFrames = { {5,382,24,39}, { 33, 381, 28, 40 }, {65, 385, 28, 36}, {97,382, 25, 39}, {126, 381, 28, 40}, {158, 383, 28, 38} };
    std::vector<std::vector<int>> walkUpFrames = { {5,426,24,39}, { 34, 425, 28, 40 }, {66, 429, 27, 36}, {97, 426, 25, 39}, {126, 425, 28, 40}, {158, 427, 28, 38} };
    for (int i = 0; i < 6; i++) walkDownRightFrames.push_back({ walkDownFrames[i][0], walkDownFrames[i][1], walkDownFrames[i][2], walkDownFrames[i][3] });
    for (int i = 0; i < 6; i++) walkUpRightFrames.push_back({ walkUpFrames[i][0], walkUpFrames[i][1], walkUpFrames[i][2], walkUpFrames[i][3] });

    // 3. 대쉬 (Dash)
    std::vector<std::vector<int>> dashDownFrames = { {5,483,28,38}, { 37, 486, 27, 35 }, {68, 487, 27, 34}, {99, 484, 32, 37} };
    std::vector<std::vector<int>> dashUpFrames = { {6,525,28,38}, { 39, 528, 27, 35 }, {71, 530, 27, 33}, {103, 527, 31, 36} };
    for (int i = 0; i < 3; i++) dashPrepFrames.push_back({ 5 + (i * 28), 698, 24, 39 });
    for (int i = 0; i < 4; i++) dashDownRightFrames.push_back({ dashDownFrames[i][0],dashDownFrames[i][1],dashDownFrames[i][2], dashDownFrames[i][3] });
    for (int i = 0; i < 4; i++) dashUpRightFrames.push_back({ dashUpFrames[i][0],dashUpFrames[i][1],dashUpFrames[i][2], dashUpFrames[i][3] });

    // 4. 특수 (Jump, Snap, Shoot)
    int summonFramesY = 643;
    std::vector<std::vector<int>> jumpFrames = { {5,585,24,38}, { 33, 587, 24, 38 }, { 61, 584, 24, 38}, {89, 583, 24, 40}, {117, 583, 24, 40}, {145, 587, 24, 36}, {173, 589, 26, 34} , { 203, 589, 28, 34 } };
    std::vector<std::vector<int>> summonFrames = { { 5, summonFramesY, 26, 39}, { 34, summonFramesY, 27, 39 }, { 66, summonFramesY, 27, 39}, {97, summonFramesY, 27, 39}, {128, summonFramesY, 30, 39}, {162, summonFramesY, 31, 40}, {197, summonFramesY, 27, 39} };
    for (int i = 0; i < 8; i++) jumpFrontFrames.push_back({ jumpFrames[i][0], jumpFrames[i][1], jumpFrames[i][2], jumpFrames[i][3] });
    for (int i = 0; i < 7; i++) summonFrontFrames.push_back({ summonFrames[i][0], summonFrames[i][1], summonFrames[i][2], summonFrames[i][3] });

    // (사격 모션은 걷기로 대체하므로 삭제됨)

    // 5. 죽음 (Death)
    std::vector<std::vector<int>> dieBackFrames = { { 5, 864, 30, 39 }, {5,917,33,32}, {42, 920, 31, 29}, {77, 925, 36, 24}, {117, 925, 33, 24}, { 154, 923, 32, 26}, {190, 923, 36, 20}, {230, 927, 36, 22} , {270, 928, 36, 21} };
    std::vector<std::vector<int>> dieFrontFrames = { { 5, 864, 30, 39 }, {5,996,33,32}, {42, 999, 31, 29}, {77, 1007, 36, 21}, {117, 1005, 33, 23}, { 154, 1002, 32, 26}, {190, 1007, 36, 21}, {230, 1006, 36, 22} , {270, 1007, 36, 21} };
    for (int i = 0; i < 9; i++) dieBackRightFrames.push_back({ dieBackFrames[i][0], dieBackFrames[i][1], dieBackFrames[i][2], dieBackFrames[i][3] });
    for (int i = 0; i < 9; i++) dieFrontRightFrames.push_back({ dieFrontFrames[i][0], dieFrontFrames[i][1], dieFrontFrames[i][2], dieFrontFrames[i][3] });

    currentAnim = &idleFrontFrames;
    currentFrame = 0;
    frameTimer = SDL_GetTicks();
    srcRect = (*currentAnim)[0];
}

Boss::~Boss() {
    for (auto b : bullets) delete b;
    bullets.clear();
}

void Boss::UpdateAnimation() {
    if (currentAnim->empty()) return;

    int currentDelay = animDelay;
    if (currentPattern == BossPattern::DASH && isDashing) currentDelay = 50;

    if (SDL_GetTicks() > frameTimer + currentDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }
}

Vector2D Boss::GetWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
}

void Boss::Update(float deltaTime, Vector2D playerPos, std::vector<Enemy*>& mapEnemies) {
    // 좌표/동작 통일: 보스 총알도 플레이어/적과 동일하게 매 프레임 업데이트 및 정리
    for (auto it = bullets.begin(); it != bullets.end(); ) {
        (*it)->Update(deltaTime);
        Vector2D bPos = (*it)->GetPosition();
        if ((levelMap && levelMap->IsBulletBlocked(bPos.x, bPos.y)) || (*it)->IsDead()) {
            delete* it;
            it = bullets.erase(it);
        }
        else {
            ++it;
        }
    }

    // 1. 죽었을 때 애니메이션 처리
    if (hp <= 0) {
        if (currentAnim && currentFrame < (int)currentAnim->size() - 1) {
            if (SDL_GetTicks() > frameTimer + animDelay) {
                currentFrame++;
                srcRect = (*currentAnim)[currentFrame];
                frameTimer = SDL_GetTicks();
            }
        }
        else {
            // ★ 마지막 프레임에 도달하면 완전 사망 판정!
            isFullyDead = true;
        }

        // 좌표계 통일: destRect는 월드 좌표
        destRect.x = (int)(position.x);
        destRect.y = (int)(position.y);
        destRect.w = (int)(width * GLOBAL_SCALE);
        destRect.h = (int)(height * GLOBAL_SCALE);
        return;
    }

    Vector2D centerPos = GetWorldCenter();
    Vector2D aimDir = (playerPos - centerPos).Normalized();
    float distToPlayer = (playerPos - centerPos).Length();

    // 2. 패턴 로직
    switch (currentPattern) {
    case BossPattern::COOLDOWN:
        if (SDL_GetTicks() < stateTimer + 1000) {
            velocity = { 0, 0 };
        }
        else {
            if (distToPlayer > 100.0f) velocity = aimDir * speed;
            else velocity = { 0, 0 };

            if (SDL_GetTicks() > lastFireTime + 300) {
                if (burstShotsFired < 6) {
                    bullets.push_back(new Bullet(pRenderer, centerPos.x, centerPos.y, aimDir, bossWeaponProfile));
                    burstShotsFired++;
                    lastFireTime = SDL_GetTicks();
                }
                else if (SDL_GetTicks() > lastFireTime + 1500) burstShotsFired = 0;
            }
        }

        if (SDL_GetTicks() > lastPatternTime + 5000) {
            // ★ 필드에 적이 3마리 미만일 때만 '소환 패턴(2)'이 선택지에 포함됨
            int randLimit = (mapEnemies.size() < 3) ? 3 : 2; // 3마리 미만이면 0~2, 아니면 0~1
            int randPattern = rand() % randLimit;

            if (randPattern == 0) currentPattern = BossPattern::JUMP_CIRCLE;
            else if (randPattern == 1) currentPattern = BossPattern::DASH;
            else if (randPattern == 2) currentPattern = BossPattern::SUMMON; // 여기서 2번이 걸림

            stateTimer = SDL_GetTicks();
            burstShotsFired = 0;
        }
        break;

    case BossPattern::JUMP_CIRCLE:
        velocity = { 0, 0 };
        if (SDL_GetTicks() > stateTimer + 1000) {
            for (int i = 0; i < 12; i++) {
                float angle = static_cast<float>(i * 30.0 * (M_PI / 180.0));
                bullets.push_back(new Bullet(
                    pRenderer,
                    centerPos.x,
                    centerPos.y,
                    { static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)) },
                    bossWeaponProfile
                ));
            }
            currentPattern = BossPattern::COOLDOWN;
            lastPatternTime = SDL_GetTicks();
            stateTimer = SDL_GetTicks();
        }
        break;

    case BossPattern::DASH:
        if (!isDashing) {
            velocity = { 0, 0 };
            if (SDL_GetTicks() > stateTimer + 800) { dashDir = aimDir; isDashing = true; }
        }
        else {
            velocity = dashDir * (speed * 4.5f);
            if (SDL_GetTicks() > stateTimer + 2300 || (levelMap && levelMap->IsWallAt(centerPos.x, centerPos.y))) {
                isDashing = false;
                currentPattern = BossPattern::COOLDOWN;
                lastPatternTime = SDL_GetTicks();
                stateTimer = SDL_GetTicks();
            }
        }
        break;

    case BossPattern::SUMMON:
        velocity = { 0, 0 };
        // 기를 모으는 시간 (1.2초) 뒤에 소환
        if (SDL_GetTicks() > stateTimer + 1200) {

            // ★ 필드 제한 상관없이 이 패턴이 실행됐다면 무조건 2마리 소환!
            for (int i = 0; i < 2; ++i) {
                // 보스 위치 기준 랜덤 오프셋 생성
                float spawnX = position.x + (rand() % 300 - 150);
                float spawnY = position.y + (rand() % 300 - 150);

                // 맵 밖으로 나가거나 벽 안에 스폰되지 않게 체크
                if (levelMap && !levelMap->IsWallAt(spawnX, spawnY)) {
                    Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", pRenderer, spawnX, spawnY);
                    newEnemy->SetMap(levelMap);
                    mapEnemies.push_back(newEnemy);
                }
                else {
                    // 만약 벽이라서 실패했다면 보스 바로 옆에라도 소환
                    Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", pRenderer, position.x, position.y);
                    newEnemy->SetMap(levelMap);
                    mapEnemies.push_back(newEnemy);
                }
            }

            currentPattern = BossPattern::COOLDOWN;
            lastPatternTime = SDL_GetTicks();
            stateTimer = SDL_GetTicks();
        }
        break;
    }

    // 3. ★ 물리 업데이트 (단 한 번만 수행!)
    GameObject::Update(deltaTime);
    if (levelMap) {
        // 히트박스 크기를 반영하여 벽 충돌 해결
        levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, false);
    }

    // 4. ★ 월드 좌표 갱신 (렌더링은 Render에서 카메라 보정)
    destRect.x = (int)(position.x);
    destRect.y = (int)(position.y);
    destRect.w = (int)(width * GLOBAL_SCALE); // 이미 생성자에서 width를 키웠으므로 *2 생략
    destRect.h = (int)(height * GLOBAL_SCALE);

    // =========================================================
    // ★ 5. 8방향 애니메이션 대칭 판별
    // =========================================================
    bool isRight = (aimDir.x >= 0);
    bool isUp = (aimDir.y < 0);
    flip = isRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;

    std::vector<SDL_Rect>* targetAnim = &idleFrontFrames;

    switch (currentPattern) {
    case BossPattern::COOLDOWN:
        if (velocity.Length() > 0.1f) {
            targetAnim = isUp ? &walkUpRightFrames : &walkDownRightFrames;
        }
        else {
            // ★ 수정: 사격 애니메이션 제거하고 기본 대기 애니메이션 재생
            targetAnim = isUp ? &idleUpRightFrames : &idleFrontFrames;
            // 정면 대기일 때도 플레이어가 있는 방향을 바라보게 flip 허용
            if (!isUp) flip = isRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
        }
        break;

    case BossPattern::JUMP_CIRCLE:
        targetAnim = &jumpFrontFrames;
        flip = SDL_FLIP_NONE;
        break;

    case BossPattern::DASH:
        if (!isDashing) {
            targetAnim = &dashPrepFrames;
            flip = SDL_FLIP_NONE;
        }
        else {
            bool dashUp = (dashDir.y < 0);
            targetAnim = dashUp ? &dashUpRightFrames : &dashDownRightFrames;
            flip = (dashDir.x >= 0) ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
        }
        break;

    case BossPattern::SUMMON:
        targetAnim = &summonFrontFrames;
        flip = SDL_FLIP_NONE;
        break;
    }

    if (currentAnim != targetAnim) {
        currentAnim = targetAnim;
        currentFrame = 0;
    }

    UpdateAnimation();
}

void Boss::TakeDamage(double damage) {
    if (hp <= 0) return;

    hp -= static_cast<int>(damage);

    if (hp <= 0) {
        currentPattern = BossPattern::COOLDOWN;

        // ★ 수정: 보스가 죽는 순간 뒤를 보고 있었는지 앞을 보고 있었는지 판별하여 알맞은 모션 재생!
        if (currentAnim == &idleUpRightFrames || currentAnim == &walkUpRightFrames || currentAnim == &dashUpRightFrames) {
            currentAnim = &dieBackRightFrames;  // 뒤로 넘어지기
        }
        else {
            currentAnim = &dieFrontRightFrames; // 앞으로 넘어지기
        }

        currentFrame = 0;
        srcRect = (*currentAnim)[0];
        frameTimer = SDL_GetTicks();
        return;
    }

    if (currentPattern == BossPattern::DASH && isDashing) {
        isDashing = false;
        velocity = { 0, 0 };
        currentPattern = BossPattern::COOLDOWN;
        lastPatternTime = SDL_GetTicks();
        stateTimer = SDL_GetTicks(); // ★ 돌진 캔슬 후에도 1초 멈춤!
        std::cout << "돌진 저지 성공!!" << std::endl;
    }
}

void Boss::Render(SDL_Renderer* ren) {
    // 붉은색 시각 효과
    if (currentPattern == BossPattern::DASH && !isDashing && hp > 0) {
        SDL_SetTextureColorMod(objTexture, 255, 100, 100);
    }
    else {
        SDL_SetTextureColorMod(objTexture, 255, 255, 255);
    }

    SDL_Rect renderRect = destRect;
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    // =========================================================
    // ★ [그림자 추가] 보스 발 밑 둥근 그림자 (살짝 더 진하게)
    // =========================================================
    int shadowCX = renderRect.x + (renderRect.w / 2);
    int shadowCY = renderRect.y + renderRect.h;
    int radiusX = (int)(renderRect.w * 0.4f);
    int radiusY = (int)(radiusX * 0.35f); // 보스는 살짝 덜 납작하게

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 120); // 반투명 검은색 (알파 120)
    for (int dy = -radiusY; dy <= radiusY; ++dy) {
        int dx = (int)(radiusX * std::sqrt(1.0 - (dy * dy) / (float)(radiusY * radiusY)));
        SDL_RenderDrawLine(ren, shadowCX - dx, shadowCY + dy, shadowCX + dx, shadowCY + dy);
    }
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    // =========================================================

    // 본체 렌더링
    SDL_RenderCopyEx(ren, this->objTexture, &srcRect, &renderRect, 0.0, nullptr, flip);
    SDL_SetTextureColorMod(objTexture, 255, 255, 255);

    // 총알은 살아있을 때만 그리기
    if (hp > 0) {
        for (auto b : bullets) b->Render(ren);
    }
}