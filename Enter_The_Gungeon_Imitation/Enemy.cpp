#include "Enemy.h"
#include "Define.h"
#include "Map.h"
#include "WeaponConfig.h"
#include "Game.h"
#include <vector>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>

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
    wallAvoidSign = 0;
    wallAvoidLockUntil = 0;
    strafeSign = 1;
    strafeSwitchTime = 0;
    width = 14; height = 25;

    // --- 애니메이션 데이터 (기존 데이터 유지) ---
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
    targetAnim = &idleSideFrames;
    animDelay = 450;
    srcRect = (*currentAnim)[0];
}

Enemy::~Enemy() {
    for (auto b : bullets) { delete b; }
    bullets.clear();
    if (equippedGun) delete equippedGun;
}

void Enemy::Update(float deltaTime, Vector2D playerPos) {
    // 총알 업데이트 및 메모리 관리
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

    // 최우선 순위: 낙사 또는 사망 애니메이션 처리
    if (isFalling || isDying) {
        UpdateDeathAnimation();
        GameObject::Update(deltaTime);
        FinalizePosition(deltaTime, true);
        return;
    }

    Vector2D centerPos = GetWorldCenter();

    // 피격 및 상태 체크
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
        ExecuteAI(deltaTime, playerPos, centerPos, (playerPos - centerPos).Length());
    }

    UpdateAnimation(animDelay);
    GameObject::Update(deltaTime);
    FinalizePosition(deltaTime, isHit);
}

void Enemy::ExecuteAI(float deltaTime, Vector2D playerPos, Vector2D centerPos, float distance) {
    // 1. 시야 판정 (Map::HasLineOfSight에서 8번 벽 체크 로직 반영됨)
    bool hasLOS = levelMap ? levelMap->HasLineOfSight(centerPos, playerPos) : false;
    const float aggroRange = ENEMY_ATTACK_RANGE * 0.75f;

    // 2. 어그로 판정
    // 처음에는 비전투 상태를 유지하고, 인식 범위 진입 시에만 추적을 시작합니다.
    // (피격 시 어그로는 TakeDamage()에서 켜집니다.)
    if (distance < aggroRange) isAgro = true;
    if (!isAgro) {
        targetAnim = &idleDownFrames;
        animDelay = 450;
        velocity = { 0, 0 }; isMoving = false;
        return;
    }

    Vector2D moveDir = { 0, 0 };
    aimDir = (playerPos - centerPos).Normalized();
    const auto pickRandomCardinalDir = []() -> Vector2D {
        const int r = std::rand() % 4;
        switch (r) {
        case 0: return Vector2D(0.0f, -1.0f); // 위
        case 1: return Vector2D(0.0f, 1.0f);  // 아래
        case 2: return Vector2D(-1.0f, 0.0f); // 왼쪽
        default: return Vector2D(1.0f, 0.0f); // 오른쪽
        }
        };
    const auto steerAroundWall = [&](Vector2D desiredDir) -> Vector2D {
        if (!levelMap) return desiredDir;
        if (desiredDir.Length() <= 0.01f) return desiredDir;

        desiredDir = desiredDir.Normalized();
        const Uint32 now = SDL_GetTicks();
        constexpr float kHardProbeDistance = 36.0f;
        constexpr float kSoftProbeDistance = 52.0f;
        constexpr float kSideOffset = 24.0f;

        Vector2D leftDir(-desiredDir.y, desiredDir.x);
        Vector2D rightDir(desiredDir.y, -desiredDir.x);
        Vector2D forwardProbe = centerPos + (desiredDir * kHardProbeDistance);
        Vector2D leftProbe = centerPos + (leftDir * kHardProbeDistance);
        Vector2D rightProbe = centerPos + (rightDir * kHardProbeDistance);

        // 하드 충돌: 정면이 막힌 경우 우회 방향을 강하게 선택
        if (!levelMap->IsWallAt(forwardProbe.x, forwardProbe.y)) {
            // 소프트 주변 인식: 벽 근처를 미리 감지해 자연스럽게 비켜가기
            Vector2D softLeftProbe = centerPos + (desiredDir * kSoftProbeDistance) + (leftDir * kSideOffset);
            Vector2D softRightProbe = centerPos + (desiredDir * kSoftProbeDistance) + (rightDir * kSideOffset);
            const bool softLeftNearWall = levelMap->IsWallAt(softLeftProbe.x, softLeftProbe.y);
            const bool softRightNearWall = levelMap->IsWallAt(softRightProbe.x, softRightProbe.y);

            if (softLeftNearWall && !softRightNearWall) {
                const int preferSign = (wallAvoidLockUntil > now && wallAvoidSign != 0) ? wallAvoidSign : +1;
                wallAvoidSign = preferSign;
                wallAvoidLockUntil = now + 260;
                const Vector2D sideDir = (preferSign < 0) ? leftDir : rightDir;
                return (desiredDir * 0.45f + sideDir * 0.55f).Normalized();
            }
            if (softRightNearWall && !softLeftNearWall) {
                const int preferSign = (wallAvoidLockUntil > now && wallAvoidSign != 0) ? wallAvoidSign : -1;
                wallAvoidSign = preferSign;
                wallAvoidLockUntil = now + 260;
                const Vector2D sideDir = (preferSign < 0) ? leftDir : rightDir;
                return (desiredDir * 0.45f + sideDir * 0.55f).Normalized();
            }
            if (wallAvoidLockUntil <= now) wallAvoidSign = 0;
            return desiredDir;
        }

        // 정면 막힘 시 좌/우 즉시 회피
        const bool leftBlocked = levelMap->IsWallAt(leftProbe.x, leftProbe.y);
        const bool rightBlocked = levelMap->IsWallAt(rightProbe.x, rightProbe.y);

        if (!leftBlocked && rightBlocked) {
            wallAvoidSign = -1;
            wallAvoidLockUntil = now + 420;
            return leftDir;
        }
        if (leftBlocked && !rightBlocked) {
            wallAvoidSign = +1;
            wallAvoidLockUntil = now + 420;
            return rightDir;
        }
        if (!leftBlocked && !rightBlocked) {
            int preferSign = 0;
            if (wallAvoidLockUntil > now && wallAvoidSign != 0) {
                preferSign = wallAvoidSign;
            }
            else {
                // 둘 다 가능하면 플레이어에 더 가까워지는 쪽을 선택합니다.
                const float leftDist = (playerPos - leftProbe).Length();
                const float rightDist = (playerPos - rightProbe).Length();
                preferSign = (leftDist <= rightDist) ? -1 : +1;
            }
            wallAvoidSign = preferSign;
            wallAvoidLockUntil = now + 420;
            return (preferSign < 0) ? leftDir : rightDir;
        }
        wallAvoidLockUntil = now + 180;
        return desiredDir;
        };

    // ---------------------------------------------------------
    // [상태 분기] 사격 가능 여부에 따른 행동 결정
    // ---------------------------------------------------------
    const float minShootDistance = ENEMY_IDEAL_MIN + 20.0f;
    const bool canShootNow = hasLOS &&
        (distance <= ENEMY_ATTACK_RANGE) &&
        (distance >= minShootDistance);

    if (canShootNow) {
        // [A] 지금 사격 가능한 상태: 거리 유지 + 사격
        if (!currentPath.empty()) {
            currentPath.clear();
            pathIndex = 0;
        }

        if (SDL_GetTicks() > lastFireTime + fireRate) {
            if (!isAiming) {
                isAiming = true;
                aimStartTime = SDL_GetTicks();
            }
        }

        // 직선 추적 + 사격 거리 유지
        if (distance > ENEMY_IDEAL_MAX) {
            // 너무 멀면 플레이어 쪽으로 접근
            moveDir = steerAroundWall(aimDir);
        }
        else if (distance < ENEMY_IDEAL_MIN) {
            // 너무 가까우면 뒤로 물러남
            moveDir = steerAroundWall(aimDir * -1.0f);
        }
        else {
            // 사격 가능 거리에서는 한 방향을 고정해 직선 이동합니다.
            // 방향 변경은 "다음 사격(현재 사격 완료 후)" 때만 수행합니다.
            if (!isAiming && wanderDir.Length() <= 0.01f) {
                wanderDir = pickRandomCardinalDir();
            }

            // 고정 직선 이동 중에도 이상거리에서 너무 벗어나지 않도록 반경 보정
            const float idealCenter = (ENEMY_IDEAL_MIN + ENEMY_IDEAL_MAX) * 0.5f;
            const float radial = (distance - idealCenter) / (ENEMY_IDEAL_MAX - ENEMY_IDEAL_MIN);
            Vector2D desired = (wanderDir + (aimDir * (-radial * 0.6f))).Normalized();
            moveDir = steerAroundWall(desired);
        }
    }
    else {
        // [B] 사격이 불가능한 상태: 사격 가능한 위치로 재배치
        isAiming = false;

        static uint32_t lastPathUpdate = 0;
        if (SDL_GetTicks() > lastPathUpdate + 500) {
            Vector2D chaseTarget = playerPos;
            if (levelMap) {
                const int playerCol = static_cast<int>(playerPos.x) / TILE_PIXEL;
                const int playerRow = static_cast<int>(playerPos.y) / TILE_PIXEL;
                const int maxRadius = static_cast<int>(ENEMY_ATTACK_RANGE / TILE_PIXEL) + 2;
                const float idealDist = (ENEMY_IDEAL_MIN + ENEMY_IDEAL_MAX) * 0.5f;

                bool found = false;
                float bestScore = 1.0e9f;
                Vector2D bestSpot = playerPos;

                // 플레이어 주변에서 "사격 가능한 위치(시야 확보 + 사거리)"를 찾아 우선 목표로 삼습니다.
                for (int radius = 1; radius <= maxRadius && !found; ++radius) {
                    for (int dy = -radius; dy <= radius; ++dy) {
                        for (int dx = -radius; dx <= radius; ++dx) {
                            if (std::abs(dx) != radius && std::abs(dy) != radius) continue;

                            const int col = playerCol + dx;
                            const int row = playerRow + dy;
                            if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) continue;

                            const Vector2D candidate(
                                col * TILE_PIXEL + TILE_PIXEL * 0.5f,
                                row * TILE_PIXEL + TILE_PIXEL * 0.5f
                            );

                            if (levelMap->IsWallAt(candidate.x, candidate.y)) continue;
                            if (!levelMap->HasLineOfSight(candidate, playerPos)) continue;

                            const float distToPlayer = (playerPos - candidate).Length();
                            if (distToPlayer > ENEMY_ATTACK_RANGE || distToPlayer < minShootDistance) continue;

                            const float distToEnemy = (candidate - centerPos).Length();
                            const float score = distToEnemy + std::abs(distToPlayer - idealDist) * 0.5f;

                            if (score < bestScore) {
                                bestScore = score;
                                bestSpot = candidate;
                                found = true;
                            }
                        }
                    }
                }

                if (found) chaseTarget = bestSpot;
            }

            // 경로를 찾지 못했을 경우를 대비해 임시 변수를 사용합니다.
            std::vector<Vector2D> newPath = levelMap ? levelMap->FindPath(centerPos, chaseTarget) : std::vector<Vector2D>();

            if (!newPath.empty()) {
                currentPath = newPath;
                std::reverse(currentPath.begin(), currentPath.end());
                pathIndex = 0;
            }
            lastPathUpdate = SDL_GetTicks();
        }

        // ★ 이 부분이 핵심입니다. _My_data nullptr 오류를 막는 최종 수문장입니다.
        if (!currentPath.empty() && pathIndex >= 0 && pathIndex < (int)currentPath.size()) {
            Vector2D targetNode = currentPath[pathIndex];
            Vector2D toNode = targetNode - centerPos;

            if (toNode.Length() < 24.0f) {
                pathIndex++;
                // 인덱스가 증가한 후 범위를 벗어나는지 즉시 확인
                if (pathIndex < (int)currentPath.size()) {
                    targetNode = currentPath[pathIndex];
                    toNode = targetNode - centerPos;
                }
            }
            moveDir = steerAroundWall(toNode.Normalized());
        }
        else {
            // 경로가 없어도 추적을 끊지 않기 위해 플레이어 쪽으로 전진합니다.
            moveDir = steerAroundWall((playerPos - centerPos).Normalized());
        }
    }

    // ---------------------------------------------------------
    // [물리 처리] 조준 멈춤 및 가속도 이동
    // ---------------------------------------------------------
    if (isAiming && canShootNow) {
        velocity = { 0, 0 };
        isMoving = false;
        if (SDL_GetTicks() > aimStartTime + 500) {
            if (equippedGun) {
                bullets.push_back(new Bullet(pRenderer, centerPos.x, centerPos.y, aimDir, equippedGun->GetProfile()));
                lastFireTime = SDL_GetTicks();
            }
            isAiming = false;
            // "다음 사격"을 위한 새 직선 이동 방향은 발사 직후에만 갱신합니다.
            wanderDir = pickRandomCardinalDir();
        }
    }
    else {
        if (!canShootNow) isAiming = false;
        isMoving = (moveDir.Length() > 0.1f);
        Vector2D targetVelocity = moveDir * speed;
        // 부드러운 이동 (lerp 0.8/0.2)
        velocity.x = velocity.x * 0.8f + targetVelocity.x * 0.2f;
        velocity.y = velocity.y * 0.8f + targetVelocity.y * 0.2f;
    }

    // ---------------------------------------------------------
    // [비주얼 처리] 방향 및 애니메이션 결정
    // ---------------------------------------------------------
    Vector2D faceDir = isMoving ? moveDir : aimDir;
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
    animDelay = isMoving ? 130 : 450;
}

void Enemy::UpdateDeathAnimation() {
    velocity = { 0, 0 };
    targetAnim = &dieFrames; // ★ 죽는 애니메이션 강제 지정
    animDelay = 150;

    // 애니메이션 갱신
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

    // 낙사 스케일링
    if (isFalling) {
        if (deathScale > 0.0f) {
            deathScale -= 0.02f;
            if (deathScale < 0.0f) deathScale = 0.0f;
        }
        if (deathScale <= 0.0f) isFullyDead = true;
    }
    else {
        // 일반 사망은 애니메이션 종료 후 2초 뒤 삭제
        if (deathStartTime != 0 && SDL_GetTicks() > deathStartTime + 2000) {
            isFullyDead = true;
        }
    }
}

void Enemy::UpdateAnimation(int delay) {
    if (!targetAnim) return;
    if (!currentAnim) currentAnim = targetAnim;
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

    destRect.x = (int)(position.x - Game::camera.x);
    destRect.y = (int)(position.y - Game::camera.y);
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
        isHit = false; // ★ 사망 시 피격 상태 강제 해제
        currentAnim = &dieFrames;
        currentFrame = 0;
        frameTimer = SDL_GetTicks();
    }
}