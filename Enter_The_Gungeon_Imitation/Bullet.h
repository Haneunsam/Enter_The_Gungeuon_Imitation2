#pragma once
#include "GameObject.h"
#include "Vector2D.h"

struct WeaponProfile;

class Bullet : public GameObject {
public:
    // 적 등 구형 호환: 고정 시트 + 데미지
    Bullet(const char* texturesheet, SDL_Renderer* ren, float x, float y, Vector2D dir, double dmg);
    // 플레이어: 무기 프로필에 맞는 총알 스프라이트·속도·수명
    Bullet(SDL_Renderer* ren, float x, float y, Vector2D dir, const WeaponProfile& profile);

    double GetDamage() const { return damage; }

    void Update(float deltaTime) override;

    void Render(SDL_Renderer* ren);

    // 이 총알이 수명이 다했는지 확인하는 함수
    bool IsDead() const { return dead; }

    // ★ 추가: 현재 총알의 중심 좌표를 반환
    Vector2D GetPosition() const { return Vector2D(position.x + width / 2, position.y + height / 2); }

    // 총알을 지우는 함수 (충돌 시 호출)
    void Destroy() { dead = true; }

private:
    Vector2D direction;
    float speed;
    Uint32 spawnTime;
    bool dead;
    double damage;
    int lifeMs;

    double angle;
};