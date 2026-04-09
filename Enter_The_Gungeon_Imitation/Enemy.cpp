#include "Enemy.h"
#include "Define.h"
#include "Map.h"
#include "WeaponConfig.h"
#include "Game.h"
#include <vector>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib> // rand() 사용

Enemy::Enemy(const char* texturesheet, SDL_Renderer* ren, float x, float y)
    : GameObject(texturesheet, ren, x, y, 0, 152, 239), levelMap(nullptr)
{
    speed = ENEMY_SPEED;
    hp = 1;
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
    isFalling = false;
    isDeadAnimationFinished = false;
    deathStartTime = 0;
    isFullyDead = false;
    deathScale = 1.0f;
    isAgro = false;
    isAiming = false;
    aimStartTime = 0;
    knockbackVelocity = { 0, 0 };
    isRecovering = false;
    recoveryStartTime = 0;
    aimDir = { 1, 0 };
    width = 14; height = 25;

    // --- AI 상태 초기화 ---
    currentState = AIState::IDLE;
    stateTimer = SDL_GetTicks();
    stateDuration = 1000 + rand() % 1000;
    wanderDir = { 0, 0 };
    strafeSign = 1;
    strafeSwitchTime = 0;
    pathIndex = 0;

    // --- 애니메이션 데이터 ---
    int idleStartY = 15; int idleSideStartX = 5; int idleGap = 15;
    for (int i = 0; i < 2; ++i) idleSideFrames.push_back({ idleSideStartX + (i * idleGap), idleStartY, width, height });
    std::vector<std::vector<int>> walkSide = { {5, 52, 13, 24}, {20, 52, 19, 24}, {38, 52, 19, 24}, {56, 52, 16, 24}, {71, 52, 19, 24}, {89, 52, 20, 24} };
    for (int i = 0; i < 6; ++i) walkSideFrames.push_back({ walkSide[i][0], walkSide[i][1], walkSide[i][2], walkSide[i][3] });
    for (int i = 0; i < 2; ++i) idleDownFrames.push_back({ 39 + (i * idleGap), idleStartY, width, height });
    int wakeDownY = 79;
    std::vector<std::vector<int>> walkDown = { {5, wakeDownY, 13, 24}, {22, wakeDownY, 19, 24}, {42, wakeDownY, 19, 24}, {62, wakeDownY, 16, 24}, {79, wakeDownY, 19, 24}, {99, wakeDownY, 20, 24} };
    for (int i = 0; i < walkDown.size(); ++i) walkDownFrames.push_back({ walkDown[i][0], walkDown[i][1], walkDown[i][2], walkDown[i][3] });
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

void Enemy::Update(float deltaTime, Vector2D playerPos, const std::vector<Enemy*>& enemies) {
    // -------------------------------------------------------------
    // 총알 업데이트 (변경 없음)
    // -------------------------------------------------------------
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

    if (isFullyDead) return;

    if (isFalling || isDying) {
        UpdateDeathAnimation();
        GameObject::Update(deltaTime);
        FinalizePosition(deltaTime, true);
        return;
    }

    Vector2D centerPos = GetWorldCenter();

    if (isHit || isRecovering) {
        int col = (int)centerPos.x / TILE_PIXEL;
        int row = (int)centerPos.y / TILE_PIXEL;

        if (levelMap && levelMap->GetTileType(col, row) == 7) {
            hp = 0; isFalling = true; isHit = false;
            position.x = (col * TILE_PIXEL) + (TILE_PIXEL / 2.0f) - (width * GLOBAL_SCALE / 2.0f);
            position.y = (row * TILE_PIXEL) + (TILE_PIXEL / 2.0f) - (height * GLOBAL_SCALE / 2.0f);
            velocity = { 0, 0 }; currentFrame = 0;
            return;
        }

        if (isHit) {
            velocity = knockbackVelocity;
            knockbackVelocity -= knockbackVelocity * KNOCKBACK_FRICTION * deltaTime;
            if (SDL_GetTicks() > hitStartTime + HIT_DURATION) {
                isHit = false; isRecovering = true; recoveryStartTime = SDL_GetTicks();
            }
            targetAnim = &hitFrames;
        }
        else {
            velocity = { 0, 0 };
            if (SDL_GetTicks() > recoveryStartTime + RECOVERY_DURATION) isRecovering = false;
        }
    }
    else {
        // AI 실행 (목표 속도 및 방향 계산)
        ExecuteAI(deltaTime, playerPos, centerPos, (playerPos - centerPos).Length());

        // ==============================================================
        // ★ 적군 겹침 방지 (Soft Collision / Separation) 로직 ★
        // ==============================================================
        Vector2D pushForce = { 0, 0 };
        float minRadius = 35.0f; // 유지해야 할 최소 거리 (히트박스 크기에 맞게 조절)

        for (Enemy* other : enemies) {
            // 자기 자신이거나, 죽어가는 적은 무시합니다.
            if (other == this || other->isDying || other->isFalling || other->isFullyDead) continue;

            Vector2D diff = centerPos - other->GetWorldCenter();
            float dist = diff.Length();

            // 다른 적이 내 반경(minRadius) 안에 들어왔다면?
            if (dist > 0 && dist < minRadius) {
                // 가까울수록 밀어내는 힘(pushStrength)이 강해집니다.
                float pushStrength = (minRadius - dist) / minRadius;

                // 밀어내는 벡터를 누적합니다. (180.0f는 밀어내는 힘의 세기)
                pushForce += diff.Normalized() * pushStrength * 180.0f;
            }
        }

        // AI가 결정한 이동 속도에 '밀어내는 힘'을 자연스럽게 섞어줍니다.
        velocity.x += pushForce.x;
        velocity.y += pushForce.y;
    }

    UpdateAnimation(animDelay);
    GameObject::Update(deltaTime);
    FinalizePosition(deltaTime, isHit);
}

void Enemy::ExecuteAI(float deltaTime, Vector2D playerPos, Vector2D centerPos, float distance) {
    // ==============================================================
    // [0] 기초 정보 세팅 및 어그로 판정
    // ==============================================================
    bool hasLOS = levelMap ? levelMap->HasLineOfSight(centerPos, playerPos) : false;
    if (distance < ENEMY_ATTACK_RANGE) isAgro = true;

    Vector2D moveDir = { 0, 0 };
    aimDir = (playerPos - centerPos).Normalized();

    // ==============================================================
    // [1] AI 목표 방향(moveDir) 결정
    // ==============================================================
    if (!isAgro) {
        if (SDL_GetTicks() > stateTimer + stateDuration) {
            if (currentState == AIState::IDLE) {
                currentState = AIState::WANDER;
                stateDuration = 1000 + rand() % 1500;
                float angle = static_cast<float>((rand() % 360) * (M_PI / 180.0));
                wanderDir = Vector2D(static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)));
            }
            else {
                currentState = AIState::IDLE;
                stateDuration = 1000 + rand() % 1500;
                wanderDir = { 0, 0 };
            }
            stateTimer = SDL_GetTicks();
        }
        moveDir = wanderDir;
    }
    else {
        if (hasLOS) {
            currentPath.clear();
            pathIndex = 0;

            if (distance <= ENEMY_ATTACK_RANGE && SDL_GetTicks() > lastFireTime + fireRate) {
                if (!isAiming) { isAiming = true; aimStartTime = SDL_GetTicks(); }
            }

            if (distance > ENEMY_IDEAL_MAX) {
                moveDir = aimDir;
            }
            else if (distance < ENEMY_IDEAL_MIN) {
                moveDir = aimDir * -1.0f;
            }
            else {
                if (SDL_GetTicks() > strafeSwitchTime) {
                    strafeSign *= -1;
                    strafeSwitchTime = SDL_GetTicks() + 800 + rand() % 800;
                }
                Vector2D strafeDir = Vector2D(aimDir.y, -aimDir.x) * (float)strafeSign;

                Vector2D checkStrafe = centerPos + (strafeDir * 40.0f);
                if (levelMap && levelMap->IsWallAt(checkStrafe.x, checkStrafe.y)) {
                    moveDir = { 0, 0 };
                }
                else {
                    moveDir = strafeDir;
                }
            }
        }
        else {
            isAiming = false;

            if (SDL_GetTicks() > stateTimer + 500) {
                std::vector<Vector2D> newPath = levelMap->FindPath(centerPos, playerPos);
                if (!newPath.empty()) {
                    currentPath = newPath;
                    std::reverse(currentPath.begin(), currentPath.end());
                    pathIndex = 0;

                    // ★ 핵심 추가: 이미 내가 있는 타일의 중심점(currentPath[0])이라면 
                    // 뒤돌아가는 바보짓을 하지 않고 바로 다음 타일(1)을 향해 출발합니다.
                    if (currentPath.size() > 1 && (currentPath[0] - centerPos).Length() < 35.0f) {
                        pathIndex = 1;
                    }
                }
                stateTimer = SDL_GetTicks();
            }

            if (!currentPath.empty() && pathIndex < (int)currentPath.size()) {
                Vector2D targetNode = currentPath[pathIndex];
                Vector2D toNode = targetNode - centerPos;

                // ★ 해결 1: 노드 도달 판정을 24.0f -> 35.0f로 넓힘
                // 코너를 돌다가 약간 멀리서 노드를 지나쳐도 정상적으로 다음 경로로 넘어갑니다.
                if (toNode.Length() < 35.0f) {
                    pathIndex++;
                    if (pathIndex < (int)currentPath.size()) {
                        targetNode = currentPath[pathIndex];
                        toNode = targetNode - centerPos;
                    }
                }
                moveDir = toNode.Normalized();
            }
        }
    }

    // ==============================================================
    // ★ [2] 글로벌 슬라이딩 센서 (모서리 진동 완벽 차단) ★
    // ==============================================================
    if (moveDir.Length() > 0.1f) {
        // ★ 해결 2: 센서를 32px로 조절. 히트박스와 딱 맞게 설정하여 허공을 벽으로 착각하지 않게 함
        float probeDist = 32.0f;
        Vector2D checkPos = centerPos + (moveDir * probeDist);

        if (levelMap && levelMap->IsWallAt(checkPos.x, checkPos.y)) {

            if (SDL_GetTicks() > wallAvoidLockUntil) {
                Vector2D avoidRight(moveDir.y, -moveDir.x);
                Vector2D avoidLeft(-moveDir.y, moveDir.x);

                // 좌우 센서는 20px로 짧게 뻗어 코너에서 양쪽 다 막혔다고 오판하는 것을 방지
                Vector2D posRight = centerPos + (moveDir + avoidRight).Normalized() * 20.0f;
                Vector2D posLeft = centerPos + (moveDir + avoidLeft).Normalized() * 20.0f;

                bool rightClear = !levelMap->IsWallAt(posRight.x, posRight.y);
                bool leftClear = !levelMap->IsWallAt(posLeft.x, posLeft.y);

                if (leftClear && !rightClear) {
                    wallAvoidSign = -1;
                }
                else if (rightClear && !leftClear) {
                    wallAvoidSign = 1;
                }
                else {
                    // ★ 해결 3: 양쪽 다 막힌 모서리여도 절대 뒤로 후진(-0.5f)하지 않음!
                    // 가야 할 최종 목표(노드 또는 플레이어)와 일치율이 높은 쪽으로 억지로 비집고 나갑니다.
                    Vector2D targetDir = (!currentPath.empty() && pathIndex < currentPath.size())
                        ? (currentPath[pathIndex] - centerPos).Normalized()
                        : aimDir;
                    float dotRight = (avoidRight.x * targetDir.x) + (avoidRight.y * targetDir.y);
                    wallAvoidSign = (dotRight > 0) ? 1 : -1;
                }

                wallAvoidLockUntil = SDL_GetTicks() + 200; // 0.2초 유지하여 진동 억제
            }

            Vector2D avoidance = (wallAvoidSign == 1) ? Vector2D(moveDir.y, -moveDir.x) : Vector2D(-moveDir.y, moveDir.x);
            // 벽에 비비며 부드럽게 전진하도록 avoidance 비율을 1.5f로 강하게 줍니다.
            moveDir = (moveDir + avoidance * 1.5f).Normalized();
        }
    }

    // ==============================================================
    // [3] 물리 적용, 사격 실행 및 애니메이션 세팅
    // ==============================================================
    if (isAiming && hasLOS && isAgro) {
        velocity = { 0, 0 };
        isMoving = false;

        if (SDL_GetTicks() > aimStartTime + 500) {
            if (equippedGun) {
                bullets.push_back(new Bullet(pRenderer, centerPos.x, centerPos.y, aimDir, equippedGun->GetProfile()));
                lastFireTime = SDL_GetTicks();
            }
            isAiming = false;
        }
    }
    else {
        isMoving = (moveDir.Length() > 0.1f);
        float currentSpeed = isAgro ? speed : speed * 0.5f;
        Vector2D targetVelocity = moveDir * currentSpeed;

        velocity.x = velocity.x * 0.8f + targetVelocity.x * 0.2f;
        velocity.y = velocity.y * 0.8f + targetVelocity.y * 0.2f;
    }

    Vector2D faceDir = (!isAgro && isMoving) ? moveDir : aimDir;
    if (faceDir.Length() == 0) faceDir = { 0, 1 };

    double angle = atan2(faceDir.y, faceDir.x) * (180.0 / M_PI);
    if (angle >= -45.0 && angle < 45.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_HORIZONTAL; }
    else if (angle >= 45.0 && angle < 135.0) { currentFacing = Facing::DOWN; flip = SDL_FLIP_NONE; }
    else if (angle >= 135.0 || angle < -135.0) { currentFacing = Facing::SIDE; flip = SDL_FLIP_NONE; }
    else if (angle >= -135.0 && angle < -45.0) { currentFacing = Facing::UP; flip = SDL_FLIP_NONE; }

    switch (currentFacing) {
    case Facing::DOWN: targetAnim = isMoving ? &walkDownFrames : &idleDownFrames; break;
    case Facing::UP:   targetAnim = isMoving ? &walkUpFrames : &idleUpFrames; break;
    case Facing::SIDE: targetAnim = isMoving ? &walkSideFrames : &idleSideFrames; break;
    }

    animDelay = isMoving ? (isAgro ? 130 : 200) : 450;
}
// -------------------------------------------------------------
// 애니메이션 및 렌더링 등 기타 메서드는 변경 없음
// -------------------------------------------------------------
void Enemy::UpdateDeathAnimation() {
    velocity = { 0, 0 };
    targetAnim = &dieFrames;
    animDelay = 150;

    if (currentAnim != targetAnim) {
        currentAnim = targetAnim;
        currentFrame = 0;
    }

    if (SDL_GetTicks() > frameTimer + animDelay) {
        if (currentFrame < currentAnim->size() - 1) {
            currentFrame++;
        }
        else if (deathStartTime == 0) {
            deathStartTime = SDL_GetTicks();
        }
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }

    if (isFalling) {
        if (deathScale > 0.0f) {
            deathScale -= 0.02f;
            if (deathScale < 0.0f) deathScale = 0.0f;
        }
        if (deathScale <= 0.0f) isFullyDead = true;
    }
    else {
        if (deathStartTime != 0 && SDL_GetTicks() > deathStartTime + 2000) {
            isFullyDead = true;
        }
    }
}

void Enemy::UpdateAnimation(int delay) {
    if (currentAnim != targetAnim) { currentAnim = targetAnim; currentFrame = 0; }
    if (currentAnim->size() > 0 && SDL_GetTicks() > frameTimer + delay) {
        currentFrame = (currentFrame + 1) % currentAnim->size();
        srcRect = (*currentAnim)[currentFrame];
        frameTimer = SDL_GetTicks();
    }
}



void Enemy::FinalizePosition(float deltaTime, bool canPassPit) {
    if (!isFalling) {
        if (position.x < 0) position.x = 0;
        if (position.y < 0) position.y = 0;
        if (position.x > ROOM_WIDTH - (width * GLOBAL_SCALE)) position.x = ROOM_WIDTH - (width * GLOBAL_SCALE);
        if (position.y > ROOM_HEIGHT - (height * GLOBAL_SCALE)) position.y = ROOM_HEIGHT - (height * GLOBAL_SCALE);
        if (levelMap) levelMap->ResolveEntityWallCollisions(position.x, position.y, width * GLOBAL_SCALE, height * GLOBAL_SCALE, canPassPit);
    }

    // 좌표계 통일: destRect는 월드 좌표로 유지
    destRect.x = (int)(position.x);
    destRect.y = (int)(position.y);
    destRect.w = (int)(width * GLOBAL_SCALE);
    destRect.h = (int)(height * GLOBAL_SCALE);

    if (!isDying && !isFalling && equippedGun) {
        Vector2D worldCenter = GetWorldCenter();
        float yAdjustment = (currentFacing == Facing::UP) ? -4.0f : (currentFacing == Facing::DOWN ? 4.0f : 0.0f);
        Vector2D compensatedCenter = { worldCenter.x + 16.0f, worldCenter.y - 10.0f + yAdjustment };
        equippedGun->UpdatePositionAndAngle(compensatedCenter, worldCenter + (aimDir * 100.0f));
    }
}

Vector2D Enemy::GetWorldCenter() const {
    return Vector2D(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
}

void Enemy::Render(SDL_Renderer* ren) {
    if (isFullyDead) return;

    SDL_Rect renderRect = destRect;
    double rotation = 0.0;

    if (isFalling) {
        int newW = (int)(destRect.w * deathScale);
        int newH = (int)(destRect.h * deathScale);
        renderRect.x = destRect.x + (destRect.w - newW) / 2;
        renderRect.y = destRect.y + (destRect.h - newH) / 2;
        renderRect.w = newW;
        renderRect.h = newH;
        rotation = (1.0 - deathScale) * 360.0;
        SDL_SetTextureAlphaMod(this->objTexture, (Uint8)(255 * deathScale));
    }

    // 렌더링 시점에만 카메라 오프셋 반영
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    SDL_RenderCopyEx(ren, this->objTexture, &srcRect, &renderRect, rotation, nullptr, flip);
    if (!isDying && !isFalling && equippedGun) equippedGun->Render(ren);
    SDL_SetTextureAlphaMod(this->objTexture, 255);
    for (auto b : bullets) b->Render(ren);
}

void Enemy::TakeDamage(double damage, Vector2D bulletDir) {
    if (isDying || isFalling || isHit || isRecovering) return;
    hp -= damage;
    isAgro = true;
    if (hp > 0) {
        isHit = true; hitStartTime = SDL_GetTicks();
        knockbackVelocity = bulletDir.Normalized() * KNOCKBACK_FORCE;
    }
    else {
        isDying = true;
        isHit = false;
        currentAnim = &dieFrames;
        currentFrame = 0;
        frameTimer = SDL_GetTicks();
    }
}