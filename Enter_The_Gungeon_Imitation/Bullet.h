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
    // 부모의 GetWorldCenter를 사용하도록 수정하거나 유지
    Vector2D GetPosition() const { return position; }
    void Destroy() { dead = true; }

    // ===================================================
    // ★ 특수 효과 및 관통 로직 변수
    // ===================================================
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