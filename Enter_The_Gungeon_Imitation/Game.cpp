#include "Define.h"
#include "Game.h"
#include "InputManager.h"
#include <iostream>

SDL_Rect Game::camera = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };

Game::Game()
    : isRunning(false), window(nullptr), renderer(nullptr), gameMap(nullptr), player(nullptr), enemy(nullptr), lastTime(0), uiTexture(nullptr) {}
Game::~Game() {}

void Game::init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen) {
    SDL_SetMainReady();
    int flags = fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        window = SDL_CreateWindow(title, xpos, ypos, width, height, flags);
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC); // VSync 추가 권장
        if (renderer) {
            SDL_RenderSetLogicalSize(renderer, WINDOW_WIDTH, WINDOW_HEIGHT);

            SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
            isRunning = true;
        }
    }
    else {
        isRunning = false; return;
    }
    IMG_Init(IMG_INIT_PNG);

    gameMap = new Map(renderer);

    player = new Player("The Robot.png", renderer, 350.0f, 250.0f);
    enemy = new Enemy("Enemies - Bullet Kin.png", renderer, 500.0f, 400.0f);
    player->SetMap(gameMap);
    enemy->SetMap(gameMap);
    lastTime = SDL_GetTicks();

    SDL_Surface* tempSurface = IMG_Load("Ui.png");
    if (tempSurface) {
        uiTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);
        SDL_FreeSurface(tempSurface);
    }
    else {
        uiTexture = nullptr;
        std::cout << "UI 이미지 로드 실패!" << std::endl;
    }
}

void Game::handleEvents() {
    InputManager::GetInstance()->Listen();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
    }
}

void Game::update() {
    Uint32 currentTime = SDL_GetTicks();
    float deltaTime = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    if (player) player->Update(deltaTime);

    if (player) {
        Game::camera.x = player->position.x + (player->width * GLOBAL_SCALE) / 2 - (Game::camera.w / 2);
        Game::camera.y = player->position.y + (player->height * GLOBAL_SCALE) / 2 - (Game::camera.h / 2);
    }

    if (Game::camera.x < 0) Game::camera.x = 0;
    if (Game::camera.y < 0) Game::camera.y = 0;
    if (Game::camera.x > ROOM_WIDTH - Game::camera.w) Game::camera.x = ROOM_WIDTH - Game::camera.w;
    if (Game::camera.y > ROOM_HEIGHT - Game::camera.h) Game::camera.y = ROOM_HEIGHT - Game::camera.h;

    if (enemy && player) {
        enemy->Update(deltaTime, player->CalculateWorldCenter());
    }

    // -------------------------------------------------------------
    // ★ 3-1. 충돌 판정 (플레이어 총알 -> 적)
    // -------------------------------------------------------------
    if (player && enemy && enemy->IsAlive()) {
        for (auto b : player->GetBullets()) {
            if (CheckCollision(b, enemy)) {
                enemy->TakeDamage(b->GetDamage(), b->velocity);
                b->Destroy();
            }
        }
    }

    // -------------------------------------------------------------
    // ★ 3-2. 충돌 판정 (적 총알 -> 플레이어)
    // -------------------------------------------------------------
    if (player && enemy && !player->IsRolling()) {
        for (auto b : enemy->GetBullets()) {
            if (CheckCollision(b, player)) {
                player->TakeDamage((int)b->GetDamage()); // int로 변환해서 적용
                b->Destroy();
            }
        }
    }

    // -------------------------------------------------------------
    // ★ 3-3. 몸통 박치기 판정
    // -------------------------------------------------------------
    if (player && enemy && enemy->IsAlive()) {
        if (CheckCollision(player, enemy)) {
            if (player->IsRolling()) {
                SDL_Rect pRect = player->GetDestRect();
                SDL_Rect eRect = enemy->GetDestRect();
                Vector2D pCenter(pRect.x + pRect.w / 2.0f, pRect.y + pRect.h / 2.0f);
                Vector2D eCenter(eRect.x + eRect.w / 2.0f, eRect.y + eRect.h / 2.0f);
                Vector2D knockbackDir = eCenter - pCenter;

                enemy->TakeDamage(1.0, knockbackDir); // 몸통 박치기도 double 데미지로!
            }
            else {
                player->TakeDamage(1);
            }
        }
    }

    // -------------------------------------------------------------
    // ★ 4. 적 사망 처리
    // -------------------------------------------------------------
    if (enemy && enemy->IsDead()) {
        std::cout << "2초 경과: 시체 정리 완료" << std::endl;
        delete enemy;
        enemy = nullptr;
    }
}

void Game::render() {
    // 1. 방 밖의 허공 지우기 (가장 밑바닥)
    SDL_SetRenderDrawColor(renderer, 29, 28, 43, 255);
    SDL_RenderClear(renderer);

    // 2. 방 바닥 및 벽 그리기
    if (gameMap) {
        gameMap->DrawMap();
    }

    // 3. 오브젝트 그리기 (바닥 위에 캐릭터)
    if (enemy) enemy->Render(renderer);
    if (player) player->Render(renderer);

    // -------------------------------------------------------------
    // ★ 4. UI 그리기 (화면 제일 위)
    // -------------------------------------------------------------
    if (player && uiTexture) {
        int currentHp = player->GetHP();
        int maxHearts = player->GetMaxHearts();

        for (int i = 0; i < maxHearts; ++i) {
            int uiWidth = 48;
            int uiHeight = 48;
            SDL_Rect destRect = { 20 + (i * 53), 20, uiWidth, uiHeight };

            SDL_Rect fullHeartRect = { 0, 0, 16, 16 };

            SDL_SetTextureColorMod(uiTexture, 80, 80, 80);
            SDL_RenderCopy(renderer, uiTexture, &fullHeartRect, &destRect);

            SDL_SetTextureColorMod(uiTexture, 255, 255, 255);

            if (currentHp >= (i + 1) * 2) {
                SDL_RenderCopy(renderer, uiTexture, &fullHeartRect, &destRect);
            }
            else if (currentHp == (i * 2) + 1) {
                SDL_Rect halfHeartRect = { 17, 0, 15, 16 };
                SDL_RenderCopy(renderer, uiTexture, &halfHeartRect, &destRect);
            }
        }
    }

    // ★ 화면에 최종적으로 쏘는 함수는 무조건 함수 맨 마지막에 딱 한 번만 있어야 합니다!
    SDL_RenderPresent(renderer);
}

void Game::clean() {
    if (player) delete player;
    if (enemy) delete enemy;
    if (gameMap) delete gameMap;
    player = nullptr;
    enemy = nullptr;
    gameMap = nullptr;

    if (uiTexture) {
        SDL_DestroyTexture(uiTexture);
        uiTexture = nullptr;
    }

    SDL_DestroyWindow(window);
    SDL_DestroyRenderer(renderer);
    IMG_Quit();
    SDL_Quit();
}

// ★ 추가: 방금 Game.h에 선언한 충돌 검사 함수의 몸통 부분!
bool Game::CheckCollision(GameObject* a, GameObject* b) {
    // a가 이미 죽은 총알이거나, b가 죽은 총알이면 충돌 안 함
    if (!a || !b) return false;

    SDL_Rect recA = a->GetDestRect();
    SDL_Rect recB = b->GetDestRect();

    // AABB (Axis-Aligned Bounding Box) 충돌 알고리즘
    return (recA.x < recB.x + recB.w &&
        recA.x + recA.w > recB.x &&
        recA.y < recB.y + recB.h &&
        recA.y + recA.h > recB.y);
}

