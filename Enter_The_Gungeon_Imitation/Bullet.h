#pragma once
#include "GameObject.h"
#include "Vector2D.h"
#include <vector>

struct WeaponProfile;
class Enemy; // 전방 선언

class Bullet : public GameObject {
public:
    Bullet(const char* texturesheet, SDL_Renderer* ren, float x, float y, Vector2D dir, double dmg);
    Bullet(SDL_Renderer* ren, float x, float y, Vector2D dir, const WeaponProfile& profile);

    double GetDamage() const { return damage; }
    void Update(float deltaTime) override;
    void Render(SDL_Renderer* ren);

    bool IsDead() const { return dead; }
    // 탄환 좌상단의 월드 좌표 반환
    Vector2D GetPosition() const { return position; }
    void Destroy() { dead = true; }

    // 충돌 처리에 사용하는 특수 효과와 타격 이력
    bool canPierce;
    bool isExplosive;
    float explosionRadius;
    std::vector<Enemy*> hitEnemies; // 이미 타격한 적 목록 (중복 타격 방지)
    bool hasHitBoss;                // 보스 중복 타격 방지

private:
    Vector2D direction;
    float speed;
    Uint32 spawnTime;
    bool dead;
    double damage;
    int lifeMs;
    double angle;
};