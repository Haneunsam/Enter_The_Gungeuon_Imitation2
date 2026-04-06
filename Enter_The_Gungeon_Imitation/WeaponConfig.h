#pragma once
#include <SDL.h>

// 무기 종류 (기본 1 + 추가 2)
enum class WeaponId {
    Default,
    Rifle,
    Plasma,
    Bullet_Kins_Gun,
    Count
};

struct WeaponProfile {
    WeaponId id;

    const char* gunTexture;
    Uint8 gunKeyR, gunKeyG, gunKeyB;
    SDL_Rect gunSrc;
    int gunRenderScale; // dest = gunSrc 크기 * scale (기존 Weapon은 *4)

    double damage;
    int fireRateMs;
    int magazineSize;
    int maxReserveAmmo;
    int startingReserve;
    int reloadTimeMs;
    bool infiniteAmmo;

    const char* bulletTexture;
    Uint8 bulletKeyR, bulletKeyG, bulletKeyB;
    SDL_Rect bulletSrc;
    int bulletW;
    int bulletH;
    float bulletSpeed;
    int bulletLifeMs;
};

inline const WeaponProfile& GetWeaponProfile(WeaponId id) {
    // 총기 PNG: 준비되면 gunTexture만 새 파일로 바꾸면 됨 (현재는 로딩 보장을 위해 Robot 시트 사용 가능)
    static const WeaponProfile def = {
        WeaponId::Default,
        "weapon.png", 98, 120, 183,
        { 1, 4, 9, 5 }, 3,
        5.0, 150,
        0, 0, 0, 0,
        true,
        "weapon.png", 98, 120, 183,
        { 3, 10, 4, 4 }, 4, 4,
        600.0f, 2000
    };

    static const WeaponProfile rifle = {
        WeaponId::Rifle,
        // TODO: "Gun_Rifle.png" 등 실제 스프라이트로 교체
        "weapon.png", 98, 120, 183, 
        { 1, 19, 26, 6 }, 3,
        8.0, 110,
        30, 120, 90, 2000,
        false,
        "weapon.png", 98, 120, 183,
        { 1, 29, 16, 6 }, 16, 6,
        880.0f, 2500
    };

    static const WeaponProfile plasma = {
        WeaponId::Plasma,
        // TODO: "Gun_Plasma.png" 등 실제 스프라이트로 교체
        "weapon.png", 98, 120, 183,
        { 1, 40, 28, 12 }, 3,
        20.0, 600,
        3, 30, 27, 3200,
        false,
        "weapon.png", 98, 120, 183,
        { 2, 64, 23, 23 }, 45, 45,
        160.0f, 7000
    };

    static const WeaponProfile bullet_Kins_Gun = {
        WeaponId::Bullet_Kins_Gun,
        "weapon.png", 98, 120, 183,
        { 1, 95, 17, 13 }, 3,
        8.0, 110,
        0, 0, 0, 0,
        true,
        "weapon.png", 98, 120, 183,
        { 2, 111, 5, 5 }, 5, 5,
        600.0f, 2000
    };
    

    switch (id) {
    case WeaponId::Default: return def;
    case WeaponId::Rifle: return rifle;
    case WeaponId::Plasma: return plasma;
    case WeaponId::Bullet_Kins_Gun: return bullet_Kins_Gun;
    default: return def;
    }
}
