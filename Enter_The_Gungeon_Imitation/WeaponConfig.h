#pragma once
#include <SDL.h>

// 플레이어 무기 3종과 적 전용 무기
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
    int gunRenderScale; // 월드 렌더링 배율 (UI는 별도로 4배 적용)

    double damage;
    int fireRateMs;
    int magazineSize;
    int maxReserveAmmo;
    int startingReserve;
    int reloadTimeMs;
    // 예비 탄약만 무한. 탄창 소모와 장전 시간은 그대로 적용.
    bool infiniteAmmo;

    // 장전 스프라이트 설정
    bool hasReloadAnim;        // 장전 스프라이트 사용 여부
    int reloadFrameCount;      // 유효한 장전 프레임 수
    SDL_Rect reloadFrames[10]; // 장전 프레임 영역 (최대 10장)

    const char* bulletTexture;
    Uint8 bulletKeyR, bulletKeyG, bulletKeyB;
    SDL_Rect bulletSrc;
    int bulletW;
    int bulletH;
    // 탄환 크기는 GLOBAL_SCALE 적용 전 픽셀, 속도는 초당 월드 이동량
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

        // 탄창 크기, 최대·시작 예비 탄약, 장전 시간(ms)
        16, 0, 0, 1000,
        true, // 예비 탄약이 무한이라는 뜻

        false, 0, {}, // 기본 총기는 빙글 도는 장전 모션 사용

        "weapon.png", 98, 120, 183,
        { 3, 10, 5, 5 }, 10, 10,
       600.0f, 2000,
        false, false, 0.0f // 기본 무기: 특수 효과 없음
    };

    static const WeaponProfile rifle = {
            WeaponId::Rifle,
            "weapon.png", 98, 120, 183,
            { 1, 19, 26, 6 }, 3,
            8.0, 110,
            30, 120, 90, 2000,
            false,

            // 라이플 장전 애니메이션 6프레임
            true, 6, { {1, 19, 26, 6}, {29, 15, 26, 10}, {57, 13, 24, 13}, {82, 6, 18, 21},{57, 13, 24, 13} ,{29, 15, 26, 10}, },

            "weapon.png", 98, 120, 183,
            { 1, 29, 16, 6 }, 16, 6,
            880.0f, 2500,
            true, false, 0.0f  // 라이플: 관통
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
            false, true, 120.0f // 플라즈마: 폭발 반경 120픽셀
    };

    static const WeaponProfile bullet_Kins_Gun = {
            WeaponId::Bullet_Kins_Gun,
            "weapon.png", 98, 120, 183,
            { 1, 95, 17, 13 }, 3,
            8.0, 110,
            0, 0, 0, 0,
            true,

            // 적은 탄창 로직 없이 프로필의 탄환 설정으로 직접 발사
            false, 0, {},

            "weapon.png", 98, 120, 183,
            { 2, 111, 6, 6 }, 10, 10,
            600.0f, 2000,
            false, false, 0.0f // 적 무기: 특수 효과 없음
    };
    

    switch (id) {
    case WeaponId::Default: return def;
    case WeaponId::Rifle: return rifle;
    case WeaponId::Plasma: return plasma;
    case WeaponId::Bullet_Kins_Gun: return bullet_Kins_Gun;
    default: return def;
    }
}
