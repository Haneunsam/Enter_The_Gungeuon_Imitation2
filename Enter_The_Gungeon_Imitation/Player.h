#pragma once
#include "GameObject.h"
#include "Weapon.h"
#include "Bullet.h"
#include "WeaponConfig.h"
#include <vector>
#include <SDL_ttf.h>
#include <SDL_image.h> // UI 이미지 로드를 위해 필요할 수 있습니다.

class Map;

class Player : public GameObject {
public:
    Player(const char* texturesheet, SDL_Renderer* ren, float x, float y);
    ~Player();

    void Update(float deltaTime) override;
    Vector2D GetWorldCenter() const override;
    void Render(SDL_Renderer* ren) override;
    std::vector<Bullet*>& GetBullets() { return bullets; }
    bool IsRolling() const { return isRolling; }
    void TakeDamage(int damage);
    bool IsDead() const { return hp <= 0; }

    double GetTotalDamage() const {
        return equippedGun ? equippedGun->GetDamage() : 0.0;
    }

    void SwitchWeapon(size_t slotIndex);
    void AddReserveAmmoToEquipped(int amount);

    int GetHP() const { return hp; }
    int GetMaxHearts() const { return maxHearts; }
    void AddMaxHeart() { maxHearts += 1; }

    void Heal(int amount) {
        hp += amount;
        int maxHp = maxHearts * 2;
        if (hp > maxHp) hp = maxHp;
    }

    void FillAmmoToMax() {
        if (equippedGun) {
            int maxRes = equippedGun->GetMaxReserve();
            int currentRes = equippedGun->GetReserveAmmo();
            int neededAmmo = maxRes - currentRes;

            if (neededAmmo > 0) {
                equippedGun->AddReserveAmmo(neededAmmo);
            }
        }
    }

    // =========================================================
    // ★ 공포탄(Blank) 관련 함수
    // =========================================================
    void AddBlank(int amount) { blanks += amount; }
    int GetBlankCount() const { return blanks; }

    // Game.cpp에서 공포탄을 썼는지 확인하고 신호를 끄는 함수
    bool ConsumeBlankSignal() {
        if (blankSignal) {
            blankSignal = false;
            return true;
        }
        return false;
    }

    Weapon* GetWeapon() const { return equippedGun; }
    SDL_Texture* GetTexture() const { return objTexture; }
    void SetMap(Map* map) { levelMap = map; }
    void RenderUI(SDL_Renderer* ren, TTF_Font* font);

    bool BounceDuringRoll(Vector2D bounceDir);

private:
    friend struct GameRegressionTests;
    Map* levelMap;
    Vector2D lastSafePos;
    std::vector<Weapon*> weapons;
    size_t weaponIndex;
    Weapon* equippedGun;
    SDL_Renderer* pRenderer;
    std::vector<Bullet*> bullets;
    Uint32 lastFireTime;

    // 구르기 관련 변수들
    bool isRolling;
    bool isInvincible;
    float rollDistance;
    float rollSpeed;
    Uint32 rollStartTime;
    int rollDuration;
    Vector2D rollDirection;
    Uint32 lastRollEndTime;

    int maxHearts;
    int hp;
    bool isHit;
    Uint32 hitStartTime;

    // =========================================================
    // ★ 공포탄 및 UI 전용 변수
    // =========================================================
    int blanks;             // 현재 공포탄 개수
    bool blankSignal;       // 공포탄 발동 신호 플래그
    SDL_Texture* uiTexture; // Ui.png 텍스처

    std::vector<SDL_Rect> rollDownFrames, rollUpFrames, rollSideFrames, rollSideBackFrames;
};
