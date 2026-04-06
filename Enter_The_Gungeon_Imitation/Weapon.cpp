#include "Weapon.h"
#include "Game.h"
#include <algorithm>
#include <cmath>

Weapon::Weapon(const WeaponProfile& p, SDL_Renderer* ren)
    : GameObject(p.gunTexture, ren, 0, 0, p.gunKeyR, p.gunKeyG, p.gunKeyB)
    , profile(p)
    , angle(0.0)
    , ammoInMag(0)
    , reserveAmmo(0)
    , isReloading(false)
    , reloadStartTime(0)
{
    width = profile.gunSrc.w;
    height = profile.gunSrc.h;
    srcRect = profile.gunSrc;

    if (profile.infiniteAmmo) {
        ammoInMag = profile.magazineSize > 0 ? profile.magazineSize : 999;
        reserveAmmo = 0;
    }
    else {
        ammoInMag = profile.magazineSize;
        reserveAmmo = std::min(profile.startingReserve, profile.maxReserveAmmo);
    }

    pivot.x = 0;
    pivot.y = (height * profile.gunRenderScale) / 2;
}

void Weapon::UpdateReload() {
    if (!isReloading) return;
    if (profile.infiniteAmmo) {
        isReloading = false;
        return;
    }
    if (SDL_GetTicks() < reloadStartTime + static_cast<Uint32>(profile.reloadTimeMs)) return;

    const int need = profile.magazineSize - ammoInMag;
    const int take = std::min(need, reserveAmmo);
    ammoInMag += take;
    reserveAmmo -= take;
    isReloading = false;
}

void Weapon::TryBeginReload() {
    if (profile.infiniteAmmo) return;
    if (isReloading) return;
    if (ammoInMag >= profile.magazineSize) return;
    if (reserveAmmo <= 0) return;

    isReloading = true;
    reloadStartTime = SDL_GetTicks();
}

bool Weapon::TryConsumeShot() {
    UpdateReload();

    if (isReloading) return false;

    if (profile.infiniteAmmo) return true;

    if (ammoInMag <= 0) {
        TryBeginReload();
        return false;
    }

    ammoInMag--;
    if (ammoInMag <= 0) TryBeginReload();
    return true;
}

void Weapon::AddReserveAmmo(int amount) {
    if (profile.infiniteAmmo || amount <= 0) return;
    reserveAmmo = std::min(profile.maxReserveAmmo, reserveAmmo + amount);
}

void Weapon::UpdatePositionAndAngle(Vector2D holderCenter, Vector2D targetPos) {
    position.x = holderCenter.x - 16;
    position.y = holderCenter.y + 10;

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;
    destRect.w = width * profile.gunRenderScale;
    destRect.h = height * profile.gunRenderScale;

    const float dx = targetPos.x - position.x;
    const float dy = targetPos.y - position.y;
    angle = atan2(dy, dx) * (180.0 / M_PI);

    if (targetPos.x < position.x) flip = SDL_FLIP_VERTICAL;
    else flip = SDL_FLIP_NONE;
}

void Weapon::Render(SDL_Renderer* ren) {
    SDL_Rect renderRect = destRect;
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;
    SDL_RenderCopyEx(ren, objTexture, &srcRect, &renderRect, angle, &pivot, flip);
}
