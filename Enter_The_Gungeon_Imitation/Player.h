#pragma once
#include "GameObject.h"
#include "Weapon.h"
#include "Bullet.h"
#include "WeaponConfig.h"
#include <vector>
#include <SDL_ttf.h> 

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

    // ★ 나중에 최대 체력 증가 아이템을 먹었을 때 쓸 함수
    void AddMaxHeart() { maxHearts += 1; }

    // 체력 회복 아이템을 먹었을 때 쓸 함수 (최대치를 넘지 않도록 방어)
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

    Weapon* GetWeapon() const { return equippedGun; }

    SDL_Texture* GetTexture() const { return objTexture; }

    void SetMap(Map* map) { levelMap = map; }

    void RenderUI(SDL_Renderer* ren, TTF_Font* font);



private:
    Map* levelMap;
    std::vector<Weapon*> weapons;
    size_t weaponIndex;
    Weapon* equippedGun;
    SDL_Renderer* pRenderer;
    std::vector<Bullet*> bullets;
    Uint32 lastFireTime;

    // 구르기(Dodge Roll) 전용 변수들
    bool isRolling;
    bool isInvincible;
    float rollDistance;
    float rollSpeed;
    Uint32 rollStartTime;
    int rollDuration;
    Vector2D rollDirection;

    int maxHearts; // ★ 최대 하트 칸 수 (기본 3)
    int hp;        // ★ 현재 체력 (기본 maxHearts * 2)
    bool isHit;            // 피격 후 무적 깜빡임 상태인가?
    Uint32 hitStartTime;   // 피격 당한 시간

    // 구르기 전용 애니메이션 (걷기/대기는 부모가 관리하므로 구르기만 남김!)
    std::vector<SDL_Rect> rollDownFrames, rollUpFrames, rollSideFrames, rollSideBackFrames;
    Uint32 lastRollEndTime;
};