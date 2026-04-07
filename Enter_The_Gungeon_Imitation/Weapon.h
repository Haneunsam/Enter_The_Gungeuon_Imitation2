#pragma once
#include "GameObject.h"
#include "Vector2D.h"
#include "WeaponConfig.h"

class Weapon : public GameObject {
public:
    Weapon(const WeaponProfile& profile, SDL_Renderer* ren);

    void UpdatePositionAndAngle(Vector2D holderCenter, Vector2D targetPos);
    void UpdateReload();

    double GetDamage() const { return profile.damage; }
    const WeaponProfile& GetProfile() const { return profile; }

    bool TryConsumeShot();
    void TryBeginReload();
    bool IsReloading() const { return isReloading; }

    int GetAmmoInMag() const { return ammoInMag; }
    int GetReserveAmmo() const { return reserveAmmo; }
    int GetMaxReserve() const { return profile.maxReserveAmmo; }

    void AddReserveAmmo(int amount);

    void Render(SDL_Renderer* ren) override;

    void RenderUI(SDL_Renderer* ren, int screenX, int screenY);

private:
    WeaponProfile profile;
    double angle;
    SDL_Point pivot;

    int ammoInMag;
    int reserveAmmo;
    bool isReloading;
    Uint32 reloadStartTime;
};
