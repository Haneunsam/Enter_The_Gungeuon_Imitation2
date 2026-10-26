#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Game.h"
#include "GameClock.h"

struct GameRegressionTests {
    static void Require(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }

    static void ClearCombat(Game& game) {
        for (auto enemy : game.enemies) delete enemy;
        game.enemies.clear();
        delete game.boss;
        game.boss = nullptr;
        for (auto bullet : game.player->GetBullets()) delete bullet;
        game.player->GetBullets().clear();
        game.isPortalActive = false;
        game.currentStage = 2;
        game.gameMap->LoadBossRoom();
        game.player->position = { 500, 500 };
    }

    static void TestReset(Game& game) {
        game.currentStage = 2;
        game.isPortalActive = true;
        game.portalRect = { 123, 456, 64, 64 };
        game.isBlankEffectActive = true;
        game.currentBlankRadius = 200;
        game.ResetGame();
        Require(game.currentStage == 0 && !game.isPortalActive, "Restart must reset stage and portal");
        Require(game.portalRect.w == 0 && !game.isBlankEffectActive && game.currentBlankRadius == 0,
            "Restart must reset portal geometry and blank effect");
        Require(game.player->GetHP() == 6 && game.player->GetBlankCount() == 2, "Restart must restore player resources");
        Require(game.enemies.size() >= 7 && game.enemies.size() <= 10, "Restart must spawn a fresh combat room");
        Require(game.player->lastSafePos.x == game.player->position.x &&
            game.player->lastSafePos.y == game.player->position.y, "Safe position must belong to the new player");
        std::cout << "PASS restart state and player resources\n";
    }

    static void TestBulletAndCache(Game& game) {
        const auto& profile = GetWeaponProfile(WeaponId::Default);
        Bullet bullet(game.renderer, 123, 456, { 1, 0 }, profile);
        const SDL_Rect rect = bullet.GetDestRect();
        Require(rect.x == 123 && rect.y == 456 && rect.w == 25 && rect.h == 25,
            "New bullets must have a render rectangle before their first update");
        Bullet legacy("The Robot.png", game.renderer, 10, 20, { 1, 0 }, 1);
        Require(legacy.GetDestRect().w == 10 && legacy.GetDestRect().h == 10, "Legacy bullet rectangle must be initialized");
        auto first = TextureManager::LoadTexture("weapon.png", game.renderer, 98, 120, 183);
        auto second = TextureManager::LoadTexture("weapon.png", game.renderer, 98, 120, 183);
        auto differentKey = TextureManager::LoadTexture("weapon.png", game.renderer, 0, 0, 0);
        Require(first && first == second && first != differentKey, "Texture cache must respect file and color key");
        {
            Weapon temporary(profile, game.renderer);
        }
        int width = 0;
        Require(SDL_QueryTexture(first, nullptr, nullptr, &width, nullptr) == 0 && width > 0,
            "Destroying an object must preserve shared textures");
        Boss boss("Bosses - Shades.png", game.renderer, 800, 600);
        Require(!boss.IsDead() && !boss.IsFullyDead(), "New boss must be alive");
        std::cout << "PASS bullet initialization, shared textures and boss initialization\n";
    }

    static void TestCollisions(Game& game) {
        for (WeaponId id : { WeaponId::Default, WeaponId::Plasma, WeaponId::Rifle }) {
            ClearCombat(game);
            auto enemy = new Enemy("Enemies - Bullet Kin.png", game.renderer, 800, 600);
            game.enemies.push_back(enemy);
            game.boss = new Boss("Bosses - Shades.png", game.renderer, 800, 600);
            const auto& profile = GetWeaponProfile(id);
            auto bullet = new Bullet(game.renderer, 800, 600, { 1, 0 }, profile);
            game.player->GetBullets().push_back(bullet);
            const int before = game.boss->GetHP();
            game.HandleCollisions(0);
            const int expectedDamage = id == WeaponId::Plasma ? 12 : id == WeaponId::Rifle ? 8 : 0;
            Require(game.boss->GetHP() == before - expectedDamage,
                "Consumed bullets must not hit boss again; piercing must still hit both targets");
            const int after = game.boss->GetHP();
            game.HandleCollisions(0);
            Require(game.boss->GetHP() == after, "Dead and already-pierced bullets must not repeat damage");
        }
        std::cout << "PASS normal, explosive and piercing collision rules\n";
    }

    static void TestBlank(Game& game) {
        ClearCombat(game);
        auto enemy = new Enemy("Enemies - Bullet Kin.png", game.renderer, 800, 600);
        enemy->SetMap(game.gameMap);
        game.enemies.push_back(enemy);
        game.boss = new Boss("Bosses - Shades.png", game.renderer, 1000, 600);
        game.boss->SetMap(game.gameMap);
        auto profile = GetWeaponProfile(WeaponId::Bullet_Kins_Gun);
        profile.bulletSpeed = 0;
        enemy->GetBullets().push_back(new Bullet(game.renderer, 500, 500, { 1, 0 }, profile));
        game.boss->GetBullets().push_back(new Bullet(game.renderer, 500, 500, { 1, 0 }, profile));
        const int hp = game.player->GetHP();
        game.player->blankSignal = true;
        game.currentState = GameState::PLAYING;
        game.lastTime = GameClock::Now();
        game.update();
        Require(game.player->GetHP() == hp, "Blank must clear incoming bullets before collision damage");
        Require(enemy->GetBullets().empty() && game.boss->GetBullets().empty(), "Blank must clear enemy and boss bullets");
        Require(game.isBlankEffectActive, "Blank must start its visual effect");
        game.render();
        std::cout << "PASS blank timing and gameplay render smoke test\n";
    }

    static void TestPause(Game& game) {
        ClearCombat(game);
        game.currentState = GameState::PLAYING;
        auto profile = GetWeaponProfile(WeaponId::Default);
        profile.bulletLifeMs = 150;
        profile.reloadTimeMs = 150;
        auto bullet = new Bullet(game.renderer, 600, 500, { 1, 0 }, profile);
        game.player->GetBullets().push_back(bullet);
        Weapon reloading(profile, game.renderer);
        Require(reloading.TryConsumeShot(), "Reload test must consume ammo");
        reloading.TryBeginReload();
        game.player->isRolling = true;
        game.player->rollStartTime = GameClock::Now();
        game.player->rollDuration = 150;
        game.player->rollDirection = { 1, 0 };
        game.lastTime = GameClock::Now();

        const auto pressGrave = [&game](Uint8 repeat) {
            SDL_Event event{};
            event.type = SDL_KEYDOWN;
            event.key.keysym.scancode = SDL_SCANCODE_GRAVE;
            event.key.repeat = repeat;
            Require(SDL_PushEvent(&event) == 1, "Pause key event must be queued");
            game.handleEvents();
        };

        pressGrave(0);
        Require(GameClock::IsPaused(), "Grave key must pause gameplay");
        pressGrave(1);
        Require(GameClock::IsPaused(), "Key repeat must not toggle pause");
        const Uint32 frozen = GameClock::Now();
        const Vector2D before = game.player->position;
        SDL_Delay(200);
        game.update();
        game.render();
        Require(GameClock::Now() == frozen, "Gameplay clock must freeze during pause");
        Require(game.player->position.x == before.x && game.player->position.y == before.y
            && bullet->position.x == 600, "Paused updates must not move actors or bullets");

        pressGrave(0);
        Require(!GameClock::IsPaused(), "Second grave press must resume gameplay");
        reloading.UpdateReload();
        Require(!reloading.TryConsumeShot(), "Pause time must not finish reloads");
        game.update();
        Require(game.player->IsRolling(), "Pause time must not finish dodge rolls");
        Require(game.player->GetBullets().size() == 1 && !bullet->IsDead(),
            "Pause time must not expire bullets");
        Require(game.player->position.x - before.x < 30,
            "Resume must not apply the paused duration as movement delta");

        pressGrave(0);
        game.ResetGame();
        Require(!GameClock::IsPaused(), "Restart must clear pause state");
        game.currentState = GameState::MENU;
        pressGrave(0);
        Require(!GameClock::IsPaused(), "Capture pause must only apply during gameplay");
        game.currentState = GameState::PLAYING;
        std::cout << "PASS capture pause, repeat suppression and frozen gameplay timers\n";
    }

    static void TestProgression(Game& game) {
        ClearCombat(game);
        game.currentStage = 0;
        game.HandleCollisions(0);
        Require(game.isPortalActive, "Cleared combat room must open portal");
        game.player->position = { static_cast<float>(game.portalRect.x), static_cast<float>(game.portalRect.y) };
        game.player->Update(0);
        game.HandleCollisions(0);
        Require(game.currentStage == 1 && game.isPortalActive, "First portal must enter reward room");
        game.player->position = { static_cast<float>(game.portalRect.x), static_cast<float>(game.portalRect.y) };
        game.player->Update(0);
        game.HandleCollisions(0);
        Require(game.currentStage == 2 && game.boss && !game.isPortalActive, "Second portal must start boss battle");
        game.boss->TakeDamage(10000);
        for (int i = 0; i < 12 && game.boss; ++i) {
            game.boss->frameTimer = GameClock::Now() - static_cast<Uint32>(game.boss->animDelay) - 1;
            game.lastTime = GameClock::Now();
            game.update();
        }
        Require(!game.boss && game.isPortalActive, "Boss death must create ending portal");
        game.player->position = { static_cast<float>(game.portalRect.x), static_cast<float>(game.portalRect.y) };
        game.player->Update(0);
        game.HandleCollisions(0);
        Require(game.currentState == GameState::ENDING, "Final portal must reach ending");
        TestReset(game);
        std::cout << "PASS full room progression, boss death and replay\n";
    }

    static void TestMapCollisions(Game& game) {
        Map& map = *game.gameMap;
        for (auto& row : map.mapArray) for (int& tile : row) tile = TILE_FLOOR;
        map.mapArray[3][3] = TILE_WALL;
        float x = 374, y = 308;
        map.ResolveEntityWallCollisions(x, y, 45, 50);
        Require(x >= 384, "Wall collision must separate the entity from a nearby wall");
        map.mapArray[3][3] = TILE_PIT;
        x = 310; y = 310;
        map.ResolveEntityWallCollisions(x, y, 45, 50, true);
        Require(x == 310 && y == 310, "Rolling must allow pit traversal");
        map.ResolveEntityWallCollisions(x, y, 45, 50, false);
        Require(x + 45 <= 288 || x >= 384 || y + 50 <= 288 || y >= 384,
            "Walking must not leave an entity inside a pit");
        map.mapArray[3][3] = 6;
        x = 310; y = 390;
        map.ResolveEntityWallCollisions(x, y, 45, 50);
        Require(y >= 392, "Wall collision must include geometry extending into a neighboring tile");
        map.LoadBossRoom();
        std::cout << "PASS nearby wall, pit and neighboring-tile collision geometry\n";
    }
    static int Run() {
    SDL_SetMainReady();
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    Game game;
    try {
        Require(SDL_Init(SDL_INIT_VIDEO) == 0, SDL_GetError());
        Require((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != 0, IMG_GetError());
        Require(TTF_Init() == 0, TTF_GetError());
        game.window = SDL_CreateWindow("Regression tests", 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_HIDDEN);
        Require(game.window != nullptr, SDL_GetError());
        game.renderer = SDL_CreateRenderer(game.window, -1, SDL_RENDERER_SOFTWARE);
        Require(game.renderer != nullptr, SDL_GetError());
        game.isRunning = true;
        TestReset(game);
        TestBulletAndCache(game);
        TestCollisions(game);
        TestBlank(game);
        TestPause(game);
        TestMapCollisions(game);
        TestProgression(game);
        game.clean();
        game.clean();
        std::cout << "PASS repeated cleanup\nAll regression tests passed.\n";
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        game.clean();
        return 1;
    }
    }
};

int main() { return GameRegressionTests::Run(); }
