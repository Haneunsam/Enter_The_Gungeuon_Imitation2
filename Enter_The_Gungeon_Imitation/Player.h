#pragma once
#include "GameObject.h"
#include "Weapon.h"
#include "Bullet.h"
#include "WeaponConfig.h"
#include <vector>
#include <SDL_ttf.h>
#include <SDL_image.h>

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

    // 공포탄(Blank) 관련 함수
    void AddBlank(int amount) { blanks += amount; }
    int GetBlankCount() const { return blanks; }

    // 발동 신호를 한 번만 반환하고 해제. 실제 효과는 Game::update에서 처리.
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

    // 새 반사가 발생한 경우에만 true 반환 (보스 구르기 피해의 중복 적용 방지)
    bool BounceDuringRoll(Vector2D bounceDir);

private:
    friend struct GameRegressionTests;
    Map* levelMap;
    Vector2D lastSafePos;
    std::vector<Weapon*> weapons;
    size_t weaponIndex;
    // weapons가 소유한 현재 무기의 별칭. 별도로 해제하지 않음.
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
    // 1 HP는 반쪽 하트, 온전한 하트 하나는 2 HP
    int hp;
    bool isHit;
    Uint32 hitStartTime;

    // 공포탄 및 UI 전용 변수
    int blanks;             // 현재 공포탄 개수
    bool blankSignal;       // 공포탄 발동 신호 플래그
    SDL_Texture* uiTexture; // Ui.png 텍스처

    std::vector<SDL_Rect> rollDownFrames, rollUpFrames, rollSideFrames, rollSideBackFrames;
};
