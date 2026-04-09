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

    // ---------------------------------------------------
    // ★ 장전 애니메이션 관련 추가
    // ---------------------------------------------------
    bool hasReloadAnim;        // 스프라이트 장전 모션을 쓸 것인가?
    int reloadFrameCount;      // 장전 프레임은 몇 장인가?
    SDL_Rect reloadFrames[10]; // 각 프레임의 좌표 (최대 10장 넉넉하게)

    const char* bulletTexture;
    Uint8 bulletKeyR, bulletKeyG, bulletKeyB;
    SDL_Rect bulletSrc;
    int bulletW;
    int bulletH;
    float bulletSpeed;
    int bulletLifeMs;

    bool canPierce;        // 관통 여부
    bool isExplosive;      // 폭발 여부
    float explosionRadius; // 폭발 범위

};

inline const WeaponProfile& GetWeaponProfile(WeaponId id) {
    static const WeaponProfile def = {
        WeaponId::Default,
        "weapon.png", 98, 120, 183,
        { 1, 2, 10, 5 }, 3,
        5.0, 150,

        // ★ 수정: 탄창 16발, 최대 예비 0, 시작 예비 0, 장전 시간 1000ms (1초)
        16, 0, 0, 1000,
        true, // 예비 탄약이 무한이라는 뜻

        false, 0, {}, // 기본 총기는 빙글 도는 장전 모션 사용

        "weapon.png", 98, 120, 183,
        { 3, 10, 5, 5 }, 10, 10,
       600.0f, 2000,
        false, false, 0.0f // ★ 기본 무기: 특수능력 없음
    };

    static const WeaponProfile rifle = {
            WeaponId::Rifle,
            "weapon.png", 98, 120, 183,
            { 1, 19, 26, 6 }, 3,
            8.0, 110,
            30, 120, 90, 2000,
            false,

            // ★ Rifle 무기: 장전 스프라이트 사용 켜기 (예시로 4장의 프레임 좌표를 넣음)
            // 실제 시트에 맞게 x, y, w, h 값을 수정해서 쓰시면 됩니다!
            true, 6, { {1, 19, 26, 6}, {29, 15, 26, 10}, {57, 13, 24, 13}, {82, 6, 18, 21},{57, 13, 24, 13} ,{29, 15, 26, 10}, },

            "weapon.png", 98, 120, 183,
            { 1, 29, 16, 6 }, 16, 6,
            880.0f, 2500,
            true, false, 0.0f  // ★ 라이플: 관통 ON
    };

    static const WeaponProfile plasma = {
            WeaponId::Plasma,
            "weapon.png", 98, 120, 183,
            { 1, 40, 28, 12 }, 3,
            20.0, 600,
            3, 30, 27, 3500,
            false,

            true, 7, { {33,29,28,28}, {63,29,31,28}, {96, 29, 36, 30}, {135, 29, 36, 27}, {214, 29, 36, 27}, {252,28,36,28}, {291,30,37,30} },

            "weapon.png", 98, 120, 183,
            { 2, 64, 23, 23 }, 45, 45,
            160.0f, 7000,
            false, true, 120.0f // ★ 플라즈마: 폭발 ON (반경 120px)
    };

    static const WeaponProfile bullet_Kins_Gun = {
            WeaponId::Bullet_Kins_Gun,
            "weapon.png", 98, 120, 183,
            { 1, 95, 17, 13 }, 3,
            8.0, 110,
            0, 0, 0, 0,
            true,

            // ★ Bullet_Kins_Gun 무기
            false, 0, {},

            "weapon.png", 98, 120, 183,
            { 2, 111, 6, 6 }, 10, 10,
            600.0f, 2000,
            false, false, 0.0f // ★ 적 무기: 특수능력 없음
    };
    

    switch (id) {
    case WeaponId::Default: return def;
    case WeaponId::Rifle: return rifle;
    case WeaponId::Plasma: return plasma;
    case WeaponId::Bullet_Kins_Gun: return bullet_Kins_Gun;
    default: return def;
    }
}
