#pragma once
#include "GameObject.h"
#include "Bullet.h"
#include "Weapon.h"
#include <vector>

class Map;
class Game;

class Enemy : public GameObject {
public:
    Enemy(const char* texturesheet, SDL_Renderer* ren, float x, float y);
    ~Enemy();

    void Update(float deltaTime, Vector2D playerPos, const std::vector<Enemy*>& enemies);
    void Render(SDL_Renderer* ren) override;

    bool IsDead() const { return isFullyDead && bullets.empty(); }
    bool IsAlive() const { return hp > 0; }
    bool IsFalling() const { return isFalling; }
    void TakeDamage(double damage, Vector2D bulletDir);
    Vector2D GetWorldCenter() const override;

    std::vector<Bullet*>& GetBullets() { return bullets; }
    void SetMap(Map* map) { levelMap = map; }
    void ApplyKnockback(Vector2D dir, float force);

private:
    // -------------------------------------------------------------
    // [1. 헬퍼 함수 - 로직 분리]
    // -------------------------------------------------------------
    void ExecuteAI(float deltaTime, Vector2D playerPos, Vector2D centerPos, float distance);
    void UpdateDeathAnimation();
    void UpdateAnimation(int delay);
    void FinalizePosition(float deltaTime, bool canPassPit = false);

    // -------------------------------------------------------------
    // [2. 데이터 멤버 - 컴포넌트 및 기본 정보]
    // -------------------------------------------------------------
    Map* levelMap;
    double hp;
    SDL_Renderer* pRenderer;

    // 무기 및 발사체
    Weapon* equippedGun;
    std::vector<Bullet*> bullets;
    Uint32 lastFireTime;
    int fireRate;

    // -------------------------------------------------------------
    // [3. 애니메이션 제어 변수]
    // -------------------------------------------------------------
    std::vector<SDL_Rect>* targetAnim;
    int animDelay;
    float deathScale = 1.0f;
    Vector2D aimDir;

    std::vector<SDL_Rect> idleSideFrames, walkSideFrames;
    std::vector<SDL_Rect> idleDownFrames, walkDownFrames;
    std::vector<SDL_Rect> idleUpFrames, walkUpFrames;
    std::vector<SDL_Rect> hitFrames, dieFrames;

    Uint32 deathStartTime;

    // -------------------------------------------------------------
    // [4. 상태 제어 변수 (State Flags)]
    // -------------------------------------------------------------
    bool isHit;
    Uint32 hitStartTime;
    Vector2D knockbackVelocity;

    bool isRecovering;
    Uint32 recoveryStartTime;

    bool isDying;
    bool isFullyDead;
    bool isDeadAnimationFinished;
    bool isFalling = false;

    bool isAgro;
    bool isAiming;
    uint32_t aimStartTime;

    // -------------------------------------------------------------
    // [5. AI 및 행동 제어]
    // -------------------------------------------------------------
    enum class AIState { IDLE, WANDER, CHASE, RETREAT, HIT, RECOVER, DYING };
    AIState currentState;

    Uint32 stateTimer;
    int stateDuration;
    Vector2D wanderDir;

    std::vector<Vector2D> currentPath; // 현재 이동 중인 경로
    int pathIndex = 0;                 // 현재 목표로 하는 경로 내의 노드 번호
    int wallAvoidSign = 0;             // -1: left, +1: right
    Uint32 wallAvoidLockUntil = 0;     // 우회 방향 고정 해제 시각
    int strafeSign = 1;                // -1: right strafe, +1: left strafe
    Uint32 strafeSwitchTime = 0;       // 좌/우(상/하) 스트레이프 전환 시각
};