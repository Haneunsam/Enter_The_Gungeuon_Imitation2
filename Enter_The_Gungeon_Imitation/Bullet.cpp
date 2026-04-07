#include "Bullet.h"
#include "Define.h"
#include "WeaponConfig.h"
#include "Game.h"
#include <cmath>

Bullet::Bullet(const char* texturesheet, SDL_Renderer* ren, float x, float y, Vector2D dir, double dmg)
    : GameObject(texturesheet, ren, x, y), direction(dir), damage(dmg), lifeMs(2000)
{
    speed = 600.0f;

    velocity = dir;
    if (velocity.Length() > 0) {
        velocity.Normalize();
    }
    velocity *= speed;

    angle = atan2(dir.y, dir.x) * (180.0 / M_PI);

    dead = false;
    spawnTime = SDL_GetTicks();

    width = 4;
    height = 4;
    srcRect = { 427, 34, width, height };
}

Bullet::Bullet(SDL_Renderer* ren, float x, float y, Vector2D dir, const WeaponProfile& p)
    : GameObject(p.bulletTexture, ren, x, y, p.bulletKeyR, p.bulletKeyG, p.bulletKeyB)
    , direction(dir)
    , damage(p.damage)
    , lifeMs(p.bulletLifeMs)
{
    speed = p.bulletSpeed;

    velocity = dir;
    if (velocity.Length() > 0) {
        velocity.Normalize();
    }
    velocity *= speed;

    angle = atan2(dir.y, dir.x) * (180.0 / M_PI);

    dead = false;
    spawnTime = SDL_GetTicks();

    width = p.bulletW;
    height = p.bulletH;
    srcRect = p.bulletSrc;
}

void Bullet::Update(float deltaTime) {
    GameObject::Update(deltaTime);

    if (SDL_GetTicks() > spawnTime + static_cast<Uint32>(lifeMs)) {
        dead = true;
    }

    if (position.x < 0 || position.y < 0 ||
        position.x > ROOM_WIDTH || position.y > ROOM_HEIGHT) {
        dead = true;
    }

    if (SDL_GetTicks() > spawnTime + static_cast<Uint32>(lifeMs)) {
        dead = true;
    }

    if (position.x < 0 || position.y < 0 ||
        position.x > ROOM_WIDTH || position.y > ROOM_HEIGHT) {
        dead = true;
    }
}

void Bullet::Render(SDL_Renderer* ren) {
    // 카메라 위치를 반영한 실제 화면 그리기 좌표 계산
    SDL_Rect renderRect = destRect;
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    // 총알의 중심(정중앙)을 기준으로 회전시킵니다.
    SDL_Point pivot = { destRect.w / 2, destRect.h / 2 };

    // SDL_RenderCopyEx를 사용해 생성자에서 계산해둔 angle 만큼 돌려서 그립니다!
    SDL_RenderCopyEx(ren, objTexture, &srcRect, &renderRect, angle, &pivot, SDL_FLIP_NONE);
}