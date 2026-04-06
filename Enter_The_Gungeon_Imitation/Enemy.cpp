#include "Enemy.h"
#include "Define.h"
#include "Map.h"
#include "WeaponConfig.h"
#include <vector>
#include <cmath>

Enemy::Enemy(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y, 0, 152, 239), levelMap(nullptr)
{
    speed = ENEMY_SPEED;
    hp = 100;

    equippedGun = new Weapon(GetWeaponProfile(WeaponId::Bullet_Kins_Gun), ren);
    pRenderer = ren;
    lastFireTime = 0;
    fireRate = ENEMY_FIRE_RATE;

    currentFrame = 0;
    frameTimer = SDL_GetTicks();
    isMoving = false;
    currentFacing = Facing::DOWN;

    isHit = false;
    isDying = false;
    isDeadAnimationFinished = false;
    deathStartTime = 0;
    isFullyDead = false; // ★ 유령 상태 초기화

    knockbackVelocity = { 0, 0 };
    isRecovering = false;
    recoveryStartTime = 0;

    currentState = AIState::IDLE;
    stateTimer = SDL_GetTicks();
    stateDuration = 2000;
    wanderDir = { 0, 0 };

    width = 14; height = 25;

    // --- 애니메이션 좌표 세팅 (기존 코드와 완벽 동일하므로 생략하지 않고 그대로 유지) ---
    int idleStartY = 15;
    int idleSideStartX = 5;
    int idleGap = 15;
    for (int i = 0; i < 2; ++i) idleSideFrames.push_back({ idleSideStartX + (i * idleGap), idleStartY, width, height });

    std::vector<std::vector<int>> walkSide = { {5, 52, 13, 24}, {20, 52, 19, 24}, {38, 52, 19, 24}, {56, 52, 16, 24}, {71, 52, 19, 24}, {89, 52, 20, 24} };
    for (int i = 0; i < 6; ++i) walkSideFrames.push_back({ walkSide[i][0], walkSide[i][1], walkSide[i][2], walkSide[i][3] });

    for (int i = 0; i < 2; ++i) idleDownFrames.push_back({ 39 + (i * idleGap), idleStartY, width, height });

    int wakeDownY = 79;
    std::vector<std::vector<int>> walkDown = { {5, wakeDownY, 13, 24}, {22, wakeDownY, 19, 24}, {42, wakeDownY, 19, 24}, {62, wakeDownY, 16, 24}, {79, wakeDownY, 19, 24}, {99, wakeDownY, 20, 24} };
    for (int i = 0; i < walkDown.size(); ++i) walkDownFrames.push_back({ walkDown[i][0], walkDown[i][1], walkDown[i][2], walkDown[i][3] });

    int idleUpStartY = 0;
    for (int i = 0; i < 2; ++i) idleUpFrames.push_back({ 73 + (i * idleGap), idleStartY, width, height });

    int wakeUpY = 106;
    std::vector<std::vector<int>> walkUp = { {5, wakeUpY, 13, 24}, {18, wakeUpY, 19, 24}, {36, wakeUpY, 19, 24}, {56, wakeUpY, 14, 24}, {71, wakeUpY, 19, 24}, {89, wakeUpY, 16, 24} };
    for (int i = 0; i < walkUp.size(); ++i) walkUpFrames.push_back({ walkUp[i][0], walkUp[i][1], walkUp[i][2], walkUp[i][3] });

    int hitFrameY = 250;
    std::vector<std::vector<int>> hitFrame = { {5, hitFrameY, width, height},{20, hitFrameY, width, height},{42, hitFrameY, 16, height}, {59, hitFrameY, 18, height },{78, hitFrameY, 18, height},{96, hitFrameY, 18, height}, {115, hitFrameY, 18, height},{133, hitFrameY, 18, height},{152, hitFrameY, 18, height}, {170, hitFrameY, 18, height} };
    for (int i = 0; i < 10; ++i) hitFrames.push_back({ hitFrame[i][0], hitFrame[i][1], hitFrame[i][2], hitFrame[i][3] });

    int dieFrameY = 290;
    std::vector<std::vector<int>> dieFrame = { {5, dieFrameY, 18, height},{24, dieFrameY, 22, height},{48, dieFrameY, 24, height}, {74, dieFrameY, 24, height } };
    for (int i = 0; i < 4; ++i) dieFrames.push_back({ dieFrame[i][0], dieFrame[i][1], dieFrame[i][2], dieFrame[i][3] });

    currentAnim = &idleSideFrames;
    srcRect = (*currentAnim)[0];
}

Enemy::~Enemy() {
    for (auto b : bullets) { delete b; }
    bullets.clear();
    if (equippedGun) delete equippedGun;
}

void Enemy::Update(float deltaTime, Vector2D playerPos) {
    // -------------------------------------------------------------
    // ★ 0.5. 총알 업데이트 (최상단 배치: 적이 죽든 말든 무조건 날아감!)
    // -------------------------------------------------------------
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

    // ★ 유령 상태(시체 완전 소멸)면 더 이상 몸통 로직(AI, 물리)을 돌리지 않고 리턴!
    if (isFullyDead) return;

    // -------------------------------------------------------------
    // ★ 0. 기본 거리 및 방향 계산
    // -------------------------------------------------------------
    Vector2D centerPos(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
    Vector2D toPlayer = playerPos - centerPos;
    float distance = sqrt((toPlayer.x * toPlayer.x) + (toPlayer.y * toPlayer.y));

    Vector2D moveDir = toPlayer;
    if (distance > 0) moveDir.Normalize();

    // -------------------------------------------------------------
    // ★ 1. 사망(Dying) 상태 처리
    // -------------------------------------------------------------
    if (isDying) {
        velocity.x = 0; velocity.y = 0;

        if (currentFrame < currentAnim->size() - 1 && SDL_GetTicks() > frameTimer + 100) {
            currentFrame++;
            srcRect = (*currentAnim)[currentFrame];
            frameTimer = SDL_GetTicks();
        }
        else if (currentFrame >= currentAnim->size() - 1 && deathStartTime == 0) {
            deathStartTime = SDL_GetTicks(); // 시체 타이머 시작
        }

        // 2초가 지났다면 시체를 숨기고 유령 상태 돌입!
        if (deathStartTime != 0 && SDL_GetTicks() > deathStartTime + 2000) {
            isDeadAnimationFinished = true;
            isFullyDead = true;
        }

        GameObject::Update(deltaTime);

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
        return;
    }

    std::vector<SDL_Rect>* targetAnim = &idleDownFrames;
    int animDelay = 120;

    // -------------------------------------------------------------
    // ★ 2. 피격(Hit) & 복구(Recovering) 상태 처리
    // -------------------------------------------------------------
    if (isHit) {
        if (SDL_GetTicks() > hitStartTime + HIT_DURATION) {
            isHit = false; isRecovering = true; recoveryStartTime = SDL_GetTicks();
        }
        velocity = knockbackVelocity;
        knockbackVelocity.x -= knockbackVelocity.x * KNOCKBACK_FRICTION * deltaTime;
        knockbackVelocity.y -= knockbackVelocity.y * KNOCKBACK_FRICTION * deltaTime;
        if (abs(knockbackVelocity.x) < 10.0f && abs(knockbackVelocity.y) < 10.0f) { knockbackVelocity.x = 0; knockbackVelocity.y = 0; }

        targetAnim = &hitFrames; animDelay = 100;
    }
    else if (isRecovering) {
        velocity = { 0, 0 };
        if (SDL_GetTicks() > recoveryStartTime + RECOVERY_DURATION) { isRecovering = false; }
        targetAnim = &hitFrames; currentFrame = currentAnim->size() - 1;
    }
    // -------------------------------------------------------------
    // ★ 3. 일반 AI 상태 (카이팅 + 무빙)
    // -------------------------------------------------------------
    else {
        isMoving = false; velocity = { 0, 0 };

        if (distance < ENEMY_ATTACK_RANGE) {
            if (distance > ENEMY_IDEAL_MAX) {
                currentState = AIState::CHASE; isMoving = true; velocity = moveDir * speed;
            }
            else if (distance < ENEMY_IDEAL_MIN) {
                currentState = AIState::RETREAT; isMoving = true; velocity = moveDir * (-speed * 0.8f);
            }
            else {
                if (SDL_GetTicks() > stateTimer + stateDuration) {
                    stateTimer = SDL_GetTicks(); stateDuration = 400 + (rand() % 800);
                    int action = rand() % 3;
                    if (action == 0) wanderDir.x = -1.0f; else if (action == 1) wanderDir.x = 1.0f; else wanderDir.x = 0.0f;
                }
                if (wanderDir.x == 0.0f) {
                    currentState = AIState::IDLE; isMoving = false; velocity = { 0, 0 };
                }
                else {
                    currentState = AIState::WANDER; isMoving = true;
                    Vector2D strafeDir(-moveDir.y, moveDir.x);
                    velocity = strafeDir * (speed * 0.7f * wanderDir.x);
                }
            }

            /*if (SDL_GetTicks() > lastFireTime + fireRate) {
                Bullet* newBullet = new Bullet(BULLET_SPRITE_SHEET, pRenderer, centerPos.x, centerPos.y, moveDir, 1.0);
                bullets.push_back(newBullet);
                lastFireTime = SDL_GetTicks();
            }*/
            if (SDL_GetTicks() > lastFireTime + fireRate) {
                if (equippedGun) {
                    // 1. 현재 적이 장착한 총의 완벽한 스펙(프로필)을 가져옵니다.
                    const WeaponProfile& wp = equippedGun->GetProfile();

                    // 2. 하드코딩된 값 대신, 프로필의 텍스처와 데미지를 넣습니다.
                    Bullet* newBullet = new Bullet(pRenderer, centerPos.x, centerPos.y, moveDir, wp);

                    bullets.push_back(newBullet);

                    // 3. (옵션) 적의 연사 속도도 무기 스펙을 따라가게 하려면 아래 주석을 푸세요!
                    //fireRate = wp.fireRateMs; 

                    lastFireTime = SDL_GetTicks();
                }
            }
        }
        else {
            currentState = AIState::IDLE; isMoving = false; velocity = { 0, 0 };
        }

        double angle = atan2(moveDir.y, moveDir.x) * (180.0 / M_PI);
        if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
        else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
        else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
        else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }

        switch (currentFacing) {
        case Facing::DOWN: targetAnim = isMoving ? &walkDownFrames : &idleDownFrames; break;
        case Facing::UP:   targetAnim = isMoving ? &walkUpFrames : &idleUpFrames; break;
        case Facing::SIDE: targetAnim = isMoving ? &walkSideFrames : &idleSideFrames; break;
        }
        animDelay = isMoving ? 130 : 450;
    }

    // -------------------------------------------------------------
    // ★ 4. 애니메이션, 물리 및 맵 가두기 업데이트
    // -------------------------------------------------------------
    if (currentAnim != targetAnim) { currentAnim = targetAnim; currentFrame = 0; }

    if (currentAnim->size() > 0 && SDL_GetTicks() > frameTimer + animDelay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }

    if (!isDying && equippedGun) { equippedGun->UpdatePositionAndAngle(centerPos, playerPos); }

    GameObject::Update(deltaTime);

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
}

void Enemy::Render(SDL_Renderer* ren) {
    // ★ 시체가 완전히 소멸하기 전까지만 그립니다.
    if (!isFullyDead) {
        GameObject::Render(ren);

        if (!isDying && equippedGun) {
            equippedGun->Render(ren);
        }
    }

    // ★ 총알은 유령 상태에서도 무조건 끝까지 그립니다!
    for (auto b : bullets) {
        b->Render(ren);
    }
}

void Enemy::TakeDamage(double damage, Vector2D bulletDir) {
    if (isDying || isHit || isRecovering) return;

    hp -= damage;

    if (hp > 0) {
        isHit = true;
        hitStartTime = SDL_GetTicks();
        bulletDir.Normalize();
        knockbackVelocity = bulletDir * KNOCKBACK_FORCE;
    }
    else {
        isDying = true;
        currentAnim = &dieFrames;
        currentFrame = 0;
        srcRect = (*currentAnim)[0]; // ★ 버그 수정: 죽자마자 바로 시체 1번 프레임으로 바뀜
        frameTimer = SDL_GetTicks();
    }
}