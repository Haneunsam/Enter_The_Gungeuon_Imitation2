#include "GameClock.h"
#include "Bullet.h"
#include "Define.h"
#include "WeaponConfig.h"
#include "Game.h"
#include <cmath>

// 고정 스프라이트와 기본 속도·수명을 사용하는 탄환
Bullet::Bullet(const char* texturesheet, SDL_Renderer* ren, float x, float y, Vector2D dir, double dmg)
    : GameObject(texturesheet, ren, x, y)
{
    direction = dir;
    damage = dmg;
    lifeMs = 2000;
    speed = 600.0f;

    velocity = direction;
    if (velocity.Length() > 0) velocity.Normalize();
    velocity *= speed;

    angle = atan2(dir.y, dir.x) * (180.0 / M_PI);
    dead = false;
    spawnTime = GameClock::Now();

    // 총알 크기 설정
    width = 4;
    height = 4;
    srcRect = { 427, 34, width, height };
    destRect = { static_cast<int>(x), static_cast<int>(y),
        static_cast<int>(width * GLOBAL_SCALE), static_cast<int>(height * GLOBAL_SCALE) };

    // 프로필을 사용하지 않는 기본 탄환은 특수 효과 비활성화
    canPierce = false;
    isExplosive = false;
    explosionRadius = 0.0f;
    hasHitBoss = false;
}

// 무기 프로필의 스프라이트·성능·특수 효과를 사용하는 탄환
Bullet::Bullet(SDL_Renderer* ren, float x, float y, Vector2D dir, const WeaponProfile& p)
    : GameObject(p.bulletTexture, ren, x, y, p.bulletKeyR, p.bulletKeyG, p.bulletKeyB)
{
    direction = dir;
    damage = p.damage;
    lifeMs = p.bulletLifeMs;
    speed = p.bulletSpeed;

    velocity = direction;
    if (velocity.Length() > 0) velocity.Normalize();
    velocity *= speed;

    angle = atan2(dir.y, dir.x) * (180.0 / M_PI);
    dead = false;
    spawnTime = GameClock::Now();

    // 프로필에 저장된 크기 및 자르기 영역 적용
    width = p.bulletW;
    height = p.bulletH;
    srcRect = p.bulletSrc;
    destRect = { static_cast<int>(x), static_cast<int>(y),
        static_cast<int>(width * GLOBAL_SCALE), static_cast<int>(height * GLOBAL_SCALE) };
    canPierce = p.canPierce;
    isExplosive = p.isExplosive;
    explosionRadius = p.explosionRadius;
    hasHitBoss = false;
}

void Bullet::Update(float deltaTime) {
    if (dead) return;

    // 부모의 업데이트(위치 계산) 호출
    GameObject::Update(deltaTime);

    // 수명 다함 체크
    if (GameClock::Now() > spawnTime + static_cast<Uint32>(lifeMs)) {
        dead = true;
    }

    // 방 경계를 벗어난 탄환 제거
    if (position.x < 0 || position.y < 0 ||
        position.x > ROOM_WIDTH || position.y > ROOM_HEIGHT) {
        dead = true;
    }

    // 충돌 박스(destRect) 갱신 - 글로벌 스케일 반영
    destRect.w = static_cast<int>(width * GLOBAL_SCALE);
    destRect.h = static_cast<int>(height * GLOBAL_SCALE);
}

void Bullet::Render(SDL_Renderer* ren) {
    if (dead || !objTexture) return;

    // 카메라 위치를 반영한 실제 화면 그리기 좌표 계산
    SDL_Rect renderRect = {
        static_cast<int>(position.x - Game::camera.x),
        static_cast<int>(position.y - Game::camera.y),
        destRect.w,
        destRect.h
    };

    // 총알의 중심(정중앙)을 기준으로 회전
    SDL_Point pivot = { renderRect.w / 2, renderRect.h / 2 };

    // 계산된 angle 만큼 돌려서 그리기
    SDL_RenderCopyEx(ren, objTexture, &srcRect, &renderRect, angle, &pivot, SDL_FLIP_NONE);
}
