#include "Bullet.h"
#include "Define.h"
#include "WeaponConfig.h"

Bullet::Bullet(const char* texturesheet, SDL_Renderer* ren, float x, float y, Vector2D dir, double dmg)
    : GameObject(texturesheet, ren, x, y), direction(dir), damage(dmg), lifeMs(2000)
{
    speed = 600.0f;

    velocity = dir;
    if (velocity.Length() > 0) {
        velocity.Normalize();
    }
    velocity *= speed;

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
}