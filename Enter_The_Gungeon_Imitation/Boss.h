#pragma once
#include "GameObject.h"
#include "Weapon.h"
#include "Enemy.h" 
#include "Map.h"
#include <vector>

enum class BossPattern {
    COOLDOWN,
    JUMP_CIRCLE,
    DASH,
    SUMMON
};

class Boss : public GameObject {
public:
    Boss(const char* texturesheet, SDL_Renderer* ren, float x, float y);
    ~Boss();

    void Update(float deltaTime, Vector2D playerPos, std::vector<Enemy*>& mapEnemies);
    void Render(SDL_Renderer* ren);
    void TakeDamage(double damage);

    bool IsDead() const { return hp <= 0; }
    bool IsFullyDead() const { return isFullyDead; }
    int GetHP() const { return hp; }
    int GetMaxHP() const { return maxHp; }
    std::vector<Bullet*>& GetBullets() { return bullets; }
    void SetMap(Map* m) { levelMap = m; }
    Vector2D GetWorldCenter() const override;

private:
    friend struct GameRegressionTests;
    int hp;
    int maxHp;
    float speed;
    bool isFullyDead = false;
    Map* levelMap;
    SDL_Renderer* pRenderer;

    std::vector<Bullet*> bullets;
    WeaponProfile bossWeaponProfile;

    BossPattern currentPattern;
    Uint32 lastPatternTime;
    Uint32 stateTimer;

    int burstShotsFired;
    Uint32 lastFireTime;
    bool isDashing;
    Vector2D dashDir;

    // =========================================================
    // ★ 8방향 기반(대각선+정면) 애니메이션 프레임 벡터
    // =========================================================
    SDL_RendererFlip flip;
    std::vector<SDL_Rect>* currentAnim;
    int currentFrame;
    Uint32 frameTimer;
    int animDelay;

    // 대기 (정면, 오른쪽 위)
    std::vector<SDL_Rect> idleFrontFrames, idleUpRightFrames;

    // 걷기 (오른쪽 아래, 오른쪽 위)
    std::vector<SDL_Rect> walkDownRightFrames, walkUpRightFrames;

    // 대쉬 (준비, 오른쪽 아래, 오른쪽 위)
    std::vector<SDL_Rect> dashPrepFrames, dashDownRightFrames, dashUpRightFrames;

    // 특수 (정면)
    std::vector<SDL_Rect> jumpFrontFrames, summonFrontFrames, shootFrontFrames;

    // 죽음 (오른쪽 뒤, 오른쪽 앞)
    std::vector<SDL_Rect> dieBackRightFrames, dieFrontRightFrames;

    void UpdateAnimation();
};
