#include "GameClock.h"
#include "Boss.h"
#include "Define.h"
#include "Game.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

Boss::Boss(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y, 0, 152, 239), levelMap(nullptr), pRenderer(ren)
{
    hp = 1000;
    maxHp = hp;
    speed = PLAYER_SPEED * 0.6f;
    width = 36;
    height = 58;

    currentPattern = BossPattern::COOLDOWN;
    lastPatternTime = GameClock::Now();
    stateTimer = GameClock::Now(); // 생성 직후 1초간 대기

    burstShotsFired = 0;
    lastFireTime = 0;
    isDashing = false;

    bossWeaponProfile = GetWeaponProfile(WeaponId::Bullet_Kins_Gun);
    bossWeaponProfile.damage = 1.0f;
    bossWeaponProfile.bulletSpeed = 300.0f;

    flip = SDL_FLIP_NONE;
    animDelay = 150;

    // 대기 (Idle)
    for (int i = 0; i < 4; i++) idleFrontFrames.push_back({ 5 + (i * 28), 324, 24, 39 });
    for (int i = 0; i < 4; i++) idleUpRightFrames.push_back({ 142 + (i * 28), 324, 24, 39 });

    // 걷기 (Walk)
    std::vector<std::vector<int>> walkDownFrames = { {5,382,24,39}, { 33, 381, 28, 40 }, {65, 385, 28, 36}, {97,382, 25, 39}, {126, 381, 28, 40}, {158, 383, 28, 38} };
    std::vector<std::vector<int>> walkUpFrames = { {5,426,24,39}, { 34, 425, 28, 40 }, {66, 429, 27, 36}, {97, 426, 25, 39}, {126, 425, 28, 40}, {158, 427, 28, 38} };
    for (int i = 0; i < 6; i++) walkDownRightFrames.push_back({ walkDownFrames[i][0], walkDownFrames[i][1], walkDownFrames[i][2], walkDownFrames[i][3] });
    for (int i = 0; i < 6; i++) walkUpRightFrames.push_back({ walkUpFrames[i][0], walkUpFrames[i][1], walkUpFrames[i][2], walkUpFrames[i][3] });

    // 돌진 (Dash)
    std::vector<std::vector<int>> dashDownFrames = { {5,483,28,38}, { 37, 486, 27, 35 }, {68, 487, 27, 34}, {99, 484, 32, 37} };
    std::vector<std::vector<int>> dashUpFrames = { {6,525,28,38}, { 39, 528, 27, 35 }, {71, 530, 27, 33}, {103, 527, 31, 36} };
    for (int i = 0; i < 3; i++) dashPrepFrames.push_back({ 5 + (i * 28), 698, 24, 39 });
    for (int i = 0; i < 4; i++) dashDownRightFrames.push_back({ dashDownFrames[i][0],dashDownFrames[i][1],dashDownFrames[i][2], dashDownFrames[i][3] });
    for (int i = 0; i < 4; i++) dashUpRightFrames.push_back({ dashUpFrames[i][0],dashUpFrames[i][1],dashUpFrames[i][2], dashUpFrames[i][3] });

    // 점프와 소환
    int summonFramesY = 643;
    std::vector<std::vector<int>> jumpFrames = { {5,585,24,38}, { 33, 587, 24, 38 }, { 61, 584, 24, 38}, {89, 583, 24, 40}, {117, 583, 24, 40}, {145, 587, 24, 36}, {173, 589, 26, 34} , { 203, 589, 28, 34 } };
    std::vector<std::vector<int>> summonFrames = { { 5, summonFramesY, 26, 39}, { 34, summonFramesY, 27, 39 }, { 66, summonFramesY, 27, 39}, {97, summonFramesY, 27, 39}, {128, summonFramesY, 30, 39}, {162, summonFramesY, 31, 40}, {197, summonFramesY, 27, 39} };
    for (int i = 0; i < 8; i++) jumpFrontFrames.push_back({ jumpFrames[i][0], jumpFrames[i][1], jumpFrames[i][2], jumpFrames[i][3] });
    for (int i = 0; i < 7; i++) summonFrontFrames.push_back({ summonFrames[i][0], summonFrames[i][1], summonFrames[i][2], summonFrames[i][3] });


    // 죽음 (Death)
    std::vector<std::vector<int>> dieBackFrames = { { 5, 864, 30, 39 }, {5,917,33,32}, {42, 920, 31, 29}, {77, 925, 36, 24}, {117, 925, 33, 24}, { 154, 923, 32, 26}, {190, 923, 36, 20}, {230, 927, 36, 22} , {270, 928, 36, 21} };
    std::vector<std::vector<int>> dieFrontFrames = { { 5, 864, 30, 39 }, {5,996,33,32}, {42, 999, 31, 29}, {77, 1007, 36, 21}, {117, 1005, 33, 23}, { 154, 1002, 32, 26}, {190, 1007, 36, 21}, {230, 1006, 36, 22} , {270, 1007, 36, 21} };
    for (int i = 0; i < 9; i++) dieBackRightFrames.push_back({ dieBackFrames[i][0], dieBackFrames[i][1], dieBackFrames[i][2], dieBackFrames[i][3] });
    for (int i = 0; i < 9; i++) dieFrontRightFrames.push_back({ dieFrontFrames[i][0], dieFrontFrames[i][1], dieFrontFrames[i][2], dieFrontFrames[i][3] });

    currentAnim = &idleFrontFrames;
    currentFrame = 0;
    frameTimer = GameClock::Now();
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

    if (GameClock::Now() > frameTimer + currentDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = GameClock::Now();
    }
}

Vector2D Boss::GetWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
}

void Boss::Update(float deltaTime, Vector2D playerPos, std::vector<Enemy*>& mapEnemies) {
    // 패턴과 사망 상태를 처리하기 전에 기존 탄환 갱신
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

    // 죽었을 때 애니메이션 처리
    if (hp <= 0) {
        if (currentAnim && currentFrame < (int)currentAnim->size() - 1) {
            if (GameClock::Now() > frameTimer + animDelay) {
                currentFrame++;
                srcRect = (*currentAnim)[currentFrame];
                frameTimer = GameClock::Now();
            }
        }
        else {
            // 사망 애니메이션 종료 후 제거 가능 상태로 전환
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

    // 패턴 로직
    switch (currentPattern) {
    case BossPattern::COOLDOWN:
        if (GameClock::Now() < stateTimer + 1000) {
            velocity = { 0, 0 };
        }
        else {
            if (distToPlayer > 100.0f) velocity = aimDir * speed;
            else velocity = { 0, 0 };

            if (GameClock::Now() > lastFireTime + 300) {
                if (burstShotsFired < 6) {
                    bullets.push_back(new Bullet(pRenderer, centerPos.x, centerPos.y, aimDir, bossWeaponProfile));
                    burstShotsFired++;
                    lastFireTime = GameClock::Now();
                }
                else if (GameClock::Now() > lastFireTime + 1500) burstShotsFired = 0;
            }
        }

        if (GameClock::Now() > lastPatternTime + 5000) {
            // 적 목록에 3마리 미만이 남아 있을 때만 소환 패턴 선택
            int randLimit = (mapEnemies.size() < 3) ? 3 : 2; // 3마리 미만이면 0~2, 아니면 0~1
            int randPattern = rand() % randLimit;

            if (randPattern == 0) currentPattern = BossPattern::JUMP_CIRCLE;
            else if (randPattern == 1) currentPattern = BossPattern::DASH;
            else if (randPattern == 2) currentPattern = BossPattern::SUMMON;

            stateTimer = GameClock::Now();
            burstShotsFired = 0;
        }
        break;

    case BossPattern::JUMP_CIRCLE:
        velocity = { 0, 0 };
        if (GameClock::Now() > stateTimer + 1000) {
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
            lastPatternTime = GameClock::Now();
            stateTimer = GameClock::Now();
        }
        break;

    case BossPattern::DASH:
        if (!isDashing) {
            velocity = { 0, 0 };
            if (GameClock::Now() > stateTimer + 800) { dashDir = aimDir; isDashing = true; }
        }
        else {
            velocity = dashDir * (speed * 4.5f);
            if (GameClock::Now() > stateTimer + 2300 || (levelMap && levelMap->IsWallAt(centerPos.x, centerPos.y))) {
                isDashing = false;
                currentPattern = BossPattern::COOLDOWN;
                lastPatternTime = GameClock::Now();
                stateTimer = GameClock::Now();
            }
        }
        break;

    case BossPattern::SUMMON:
        velocity = { 0, 0 };
        // 기를 모으는 시간 (1.2초) 뒤에 소환
        if (GameClock::Now() > stateTimer + 1200) {

            // 패턴 선택 시점의 적 수와 관계없이 2마리 소환
            for (int i = 0; i < 2; ++i) {
                // 보스 위치 기준 랜덤 오프셋 생성
                float spawnX = position.x + (rand() % 300 - 150);
                float spawnY = position.y + (rand() % 300 - 150);

                // 후보 좌표의 벽·구덩이·맵 경계 검사
                if (levelMap && !levelMap->IsWallAt(spawnX, spawnY)) {
                    Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", pRenderer, spawnX, spawnY);
                    newEnemy->SetMap(levelMap);
                    mapEnemies.push_back(newEnemy);
                }
                else {
                    // 후보 위치가 막혀 있으면 보스 위치를 대체 위치로 사용
                    Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", pRenderer, position.x, position.y);
                    newEnemy->SetMap(levelMap);
                    mapEnemies.push_back(newEnemy);
                }
            }

            currentPattern = BossPattern::COOLDOWN;
            lastPatternTime = GameClock::Now();
            stateTimer = GameClock::Now();
        }
        break;
    }

    // 패턴에서 결정한 속도를 적용한 뒤 벽 충돌 해결
    GameObject::Update(deltaTime);
    if (levelMap) {
        // 히트박스 크기를 반영하여 벽 충돌 해결
        levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, false);
    }

    // 월드 좌표 갱신 (렌더링은 Render에서 카메라 보정)
    destRect.x = (int)(position.x);
    destRect.y = (int)(position.y);
    destRect.w = (int)(width * GLOBAL_SCALE);
    destRect.h = (int)(height * GLOBAL_SCALE);

    // 플레이어 방향에 맞춰 상하 프레임과 좌우 반전 선택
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
            // 정지 중에는 사격 여부와 관계없이 대기 애니메이션 사용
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

        // 피격 당시 애니메이션의 앞·뒤 방향에 맞춰 사망 모션 선택
        if (currentAnim == &idleUpRightFrames || currentAnim == &walkUpRightFrames || currentAnim == &dashUpRightFrames) {
            currentAnim = &dieBackRightFrames;  // 뒤로 넘어지기
        }
        else {
            currentAnim = &dieFrontRightFrames; // 앞으로 넘어지기
        }

        currentFrame = 0;
        srcRect = (*currentAnim)[0];
        frameTimer = GameClock::Now();
        return;
    }

    if (currentPattern == BossPattern::DASH && isDashing) {
        isDashing = false;
        velocity = { 0, 0 };
        currentPattern = BossPattern::COOLDOWN;
        lastPatternTime = GameClock::Now();
        stateTimer = GameClock::Now(); // 돌진 중단 후 1초간 대기
        std::cout << "돌진 저지 성공!!" << std::endl;
    }
}

void Boss::Render(SDL_Renderer* ren) {
    // 돌진 준비 중 붉은색으로 공격 예고
    if (currentPattern == BossPattern::DASH && !isDashing && hp > 0) {
        SDL_SetTextureColorMod(objTexture, 255, 100, 100);
    }
    else {
        SDL_SetTextureColorMod(objTexture, 255, 255, 255);
    }

    SDL_Rect renderRect = destRect;
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    // 보스 발밑의 타원 그림자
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

    // 본체 렌더링
    SDL_RenderCopyEx(ren, this->objTexture, &srcRect, &renderRect, 0.0, nullptr, flip);
    SDL_SetTextureColorMod(objTexture, 255, 255, 255);

    // 총알은 살아있을 때만 그리기
    if (hp > 0) {
        for (auto b : bullets) b->Render(ren);
    }
}