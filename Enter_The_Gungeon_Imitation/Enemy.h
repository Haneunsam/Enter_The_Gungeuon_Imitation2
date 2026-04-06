#pragma once
#include "GameObject.h"
#include "Bullet.h" // ★ 총알 클래스 포함
#include "Weapon.h"
#include <vector>

class Map;

class Enemy : public GameObject {
public:
    Enemy(const char* texturesheet, SDL_Renderer* ren, float x, float y);
    ~Enemy();

    void Update(float deltaTime, Vector2D playerPos);
    void Render(SDL_Renderer* ren) override; // ★ 적의 총알을 그리기 위해 추가


    bool IsDead() const { return isFullyDead && bullets.empty(); }
    bool IsAlive() const { return hp > 0; }
    void TakeDamage(double damage, Vector2D bulletDir);

    // ★ Game.cpp에서 적의 총알과 플레이어의 충돌을 검사할 때 꺼내 쓸 탄창
    std::vector<Bullet*>& GetBullets() { return bullets; }

    void SetMap(Map* map) { levelMap = map; }

private:
    Map* levelMap;
    double hp;

    Weapon* equippedGun;
    SDL_Renderer* pRenderer;
    std::vector<Bullet*> bullets;
    Uint32 lastFireTime;
    int fireRate;

    // -------------------------------------------------------------
    // ★ 넉백 및 피격/사망 상태 관리
    // -------------------------------------------------------------
    bool isHit;                 // 현재 피격(경직) 상태인가?
    Uint32 hitStartTime;        // 피격당한 시간
    Vector2D knockbackVelocity; // 넉백으로 밀려나는 속도

    bool isRecovering;          // 자세 복구 중인가?
    Uint32 recoveryStartTime;   // 복구 시작 시간

    bool isDying;               // 죽는 애니메이션 재생 중인가?
    bool isDeadAnimationFinished; // 죽는 애니메이션이 끝났는가? (이때 진짜 삭제됨)
    bool isFullyDead;

    // ★ 피격/사망 애니메이션 양식 (TODO: 좌표 채우기)
    std::vector<SDL_Rect> hitFrames;
    std::vector<SDL_Rect> dieFrames;
    Uint32 deathStartTime;    // 죽기 시작한 시간 기록

    enum class AIState { IDLE, WANDER, CHASE, RETREAT, HIT, RECOVER, DYING };
    AIState currentState;

    // 정찰(Wander) 관련 변수
    Uint32 stateTimer;      // 현재 동작(대기 또는 걷기)을 유지할 시간
    int stateDuration;      // 설정된 유지 시간 (ms)
    Vector2D wanderDir;     // 현재 정찰 중인 방향

    void ChooseNewWanderState(); // 다음 정찰 동작을 결정하는 함수


};