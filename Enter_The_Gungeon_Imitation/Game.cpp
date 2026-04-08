#include "Define.h"
#include "Game.h"
#include "InputManager.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

SDL_Rect Game::camera = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };

Game::Game()
    : isRunning(false), window(nullptr), renderer(nullptr), gameMap(nullptr), player(nullptr), lastTime(0), uiTexture(nullptr), menuBackgroundTexture(nullptr) {
}

Game::~Game() {}

void Game::init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen) {
    SDL_SetMainReady();
    int flags = fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

    if (TTF_Init() == -1) {
        std::cout << "TTF 초기화 실패!" << std::endl;
    }

    mainFont = TTF_OpenFont("C:\\Windows\\Fonts\\consola.ttf", 24);
    if (!mainFont) {
        std::cout << "폰트 로드 실패!: " << TTF_GetError() << std::endl;
    }

    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        window = SDL_CreateWindow(title, xpos, ypos, width, height, flags);
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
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

    // ★ 초기 상태를 메인 메뉴로 설정합니다.
    currentState = GameState::MENU;

    // ★ 메인 메뉴 배경 이미지 로드 (프로젝트 폴더에 MenuBackground.png 가 있으면 띄웁니다)
    SDL_Surface* bgSurface = IMG_Load("MenuBackground.png");
    if (bgSurface) {
        menuBackgroundTexture = SDL_CreateTextureFromSurface(renderer, bgSurface);
        SDL_FreeSurface(bgSurface);
    }

    SDL_Surface* tempSurface = IMG_Load("Ui.png");
    if (tempSurface) {
        uiTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);
        SDL_FreeSurface(tempSurface);
    }
    else {
        std::cout << "UI 이미지 로드 실패!" << std::endl;
    }

    // 맵과 엔티티 생성은 이제 ResetGame()에서 처리합니다.
    lastTime = SDL_GetTicks();
}

// ★ 새 게임을 시작하거나 재시작할 때 모든 것을 초기화하는 함수
void Game::ResetGame() {
    // 1. 기존 데이터 정리 (메모리 누수 방지)
    if (player) { delete player; player = nullptr; }
    for (auto e : enemies) { delete e; }
    enemies.clear();
    if (gameMap) { delete gameMap; gameMap = nullptr; }

    // 2. 맵 새로 생성
    gameMap = new Map(renderer);

    // 3. 플레이어 안전 스폰
    float startX, startY;
    bool isSafe = false;
    while (!isSafe) {
        startX = static_cast<float>(rand() % (ROOM_WIDTH - 200) + 100);
        startY = static_cast<float>(rand() % (ROOM_HEIGHT - 200) + 100);
        if (gameMap->IsWallAt(startX, startY) == false) {
            isSafe = true;
        }
    }
    player = new Player("The Robot.png", renderer, startX, startY);
    player->SetMap(gameMap);

    // 4. 적 스폰
    for (int i = 0; i < 5; ++i) {
        float randX, randY, distToPlayer;
        bool isOnWall = true;
        do {
            randX = 100.0f + static_cast<float>(rand() % (ROOM_WIDTH - 200));
            randY = 100.0f + static_cast<float>(rand() % (ROOM_HEIGHT - 200));
            float dx = randX - startX;
            float dy = randY - startY;
            distToPlayer = std::sqrt(dx * dx + dy * dy);
            isOnWall = gameMap->IsWallAt(randX, randY);
        } while (distToPlayer < 400.0f || isOnWall);

        Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", renderer, randX, randY);
        newEnemy->SetMap(gameMap);
        enemies.push_back(newEnemy);
    }
}

void Game::handleEvents() {
    InputManager::GetInstance()->Listen();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
    }

    // ★ 상태에 따른 엔터키(Return) 입력 처리
    if (currentState == GameState::MENU) {
        if (InputManager::GetInstance()->GetKeyPressed(SDL_SCANCODE_RETURN)) {
            ResetGame(); // 게임 데이터 세팅
            currentState = GameState::PLAYING; // 게임 시작!
        }
    }
    else if (currentState == GameState::GAMEOVER) {
        if (InputManager::GetInstance()->GetKeyPressed(SDL_SCANCODE_RETURN)) {
            currentState = GameState::MENU; // 메뉴로 돌아가기
        }
    }
}

void Game::update() {
    Uint32 currentTime = SDL_GetTicks();
    float deltaTime = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    // ★ PLAYING 상태일 때만 게임의 물리와 AI가 돌아갑니다.
    if (currentState == GameState::PLAYING) {
        if (player) player->Update(deltaTime);

        if (player) {
            Game::camera.x = static_cast<int>(player->position.x + (player->width * GLOBAL_SCALE) / 2 - (Game::camera.w / 2));
            Game::camera.y = static_cast<int>(player->position.y + (player->height * GLOBAL_SCALE) / 2 - (Game::camera.h / 2));
        }

        if (Game::camera.x < 0) Game::camera.x = 0;
        if (Game::camera.y < 0) Game::camera.y = 0;
        if (Game::camera.x > ROOM_WIDTH - Game::camera.w) Game::camera.x = ROOM_WIDTH - Game::camera.w;
        if (Game::camera.y > ROOM_HEIGHT - Game::camera.h) Game::camera.y = ROOM_HEIGHT - Game::camera.h;

        if (player) {
            for (auto e : enemies) {
                e->Update(deltaTime, player->CalculateWorldCenter(), enemies);
            }
        }

        // 3-1. 충돌 판정 (플레이어 총알 -> 적)
        if (player) {
            for (auto b : player->GetBullets()) {
                for (auto e : enemies) {
                    if (e->IsAlive() && CheckCollision(b, e)) {
                        e->TakeDamage(b->GetDamage(), b->velocity);
                        b->Destroy();
                        break;
                    }
                }
            }
        }

        // 3-2. 충돌 판정 (적 총알 -> 플레이어)
        if (player && !player->IsRolling()) {
            for (auto e : enemies) {
                for (auto b : e->GetBullets()) {
                    if (CheckCollision(b, player)) {
                        player->TakeDamage((int)b->GetDamage());
                        b->Destroy();
                    }
                }
            }
        }

        // 3-3. 몸통 박치기 판정
        if (player) {
            for (auto e : enemies) {
                if (e->IsAlive() && CheckCollision(player, e)) {
                    if (player->IsRolling()) {
                        SDL_Rect pRect = player->GetDestRect();
                        SDL_Rect eRect = e->GetDestRect();
                        Vector2D pCenter(pRect.x + pRect.w / 2.0f, pRect.y + pRect.h / 2.0f);
                        Vector2D eCenter(eRect.x + eRect.w / 2.0f, eRect.y + eRect.h / 2.0f);
                        Vector2D knockbackDir = eCenter - pCenter;

                        e->TakeDamage(1.0, knockbackDir);
                    }
                    else {
                        player->TakeDamage(1);
                    }
                }
            }
        }

        // 4. 적 사망 처리
        for (auto it = enemies.begin(); it != enemies.end(); ) {
            if ((*it)->IsDead()) {
                delete* it;
                it = enemies.erase(it);
            }
            else {
                ++it;
            }
        }

        // ★ 플레이어 사망 시 게임 오버 상태로 전환!
        if (player && player->GetHP() <= 0) {
            currentState = GameState::GAMEOVER;
        }
    }
}

void Game::render() {
    SDL_SetRenderDrawColor(renderer, 29, 28, 43, 255);
    SDL_RenderClear(renderer);

    // ★ 상태에 따라 화면을 다르게 그립니다.
    if (currentState == GameState::MENU) {
        if (menuBackgroundTexture) {
            SDL_RenderCopy(renderer, menuBackgroundTexture, NULL, NULL);
        }
        else {
            SDL_SetRenderDrawColor(renderer, 20, 20, 30, 255);
            SDL_RenderFillRect(renderer, NULL);
        }

        RenderTextCentered("ENTER THE GUNGEON CLONE", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 - 50, { 255, 255, 255, 255 });
        RenderTextCentered("Press [ENTER] to Start", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 + 50, { 200, 200, 200, 255 });
    }
    else if (currentState == GameState::PLAYING || currentState == GameState::GAMEOVER) {
        // 게임 오버 상태여도 뒤에 맵이 보이면 예쁘므로 일단 맵을 그립니다.
        if (gameMap) gameMap->DrawMap();
        for (auto e : enemies) e->Render(renderer);
        if (player) player->Render(renderer);

        // UI 렌더링
        if (player && uiTexture) {
            int currentHp = player->GetHP();
            int maxHearts = player->GetMaxHearts();
            for (int i = 0; i < maxHearts; ++i) {
                int uiWidth = 48; int uiHeight = 48;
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
        if (player && mainFont) player->RenderUI(renderer, mainFont);

        // ★ 게임 오버일 경우 반투명한 빨간 막을 씌우고 글씨를 띄웁니다.
        if (currentState == GameState::GAMEOVER) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 100, 0, 0, 150); // 반투명 빨간색
            SDL_RenderFillRect(renderer, NULL);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            RenderTextCentered("GAME OVER", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 - 40, { 255, 50, 50, 255 });
            RenderTextCentered("Press [ENTER] to return to Menu", WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 + 40, { 255, 255, 255, 255 });
        }
    }

    SDL_RenderPresent(renderer);
}

// 화면 중앙에 글씨를 예쁘게 찍어주는 헬퍼 함수
void Game::RenderTextCentered(const std::string& text, int x, int y, SDL_Color color) {
    if (!mainFont) return;

    SDL_Surface* surface = TTF_RenderUTF8_Blended(mainFont, text.c_str(), color);
    if (surface) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_Rect rect = { x - (surface->w / 2), y - (surface->h / 2), surface->w, surface->h };
        SDL_RenderCopy(renderer, texture, nullptr, &rect);

        SDL_DestroyTexture(texture);
        SDL_FreeSurface(surface);
    }
}

void Game::clean() {
    if (player) delete player;
    if (gameMap) delete gameMap;
    for (auto e : enemies) {
        delete e;
    }
    enemies.clear();

    if (uiTexture) SDL_DestroyTexture(uiTexture);
    if (menuBackgroundTexture) SDL_DestroyTexture(menuBackgroundTexture); // 메모리 누수 방지

    SDL_DestroyWindow(window);
    SDL_DestroyRenderer(renderer);
    IMG_Quit();
    SDL_Quit();
}

bool Game::CheckCollision(GameObject* a, GameObject* b) {
    if (!a || !b) return false;

    SDL_Rect recA = {
        (int)a->position.x,
        (int)a->position.y,
        (int)(a->width * GLOBAL_SCALE),
        (int)(a->height * GLOBAL_SCALE)
    };

    SDL_Rect recB = {
        (int)b->position.x,
        (int)b->position.y,
        (int)(b->width * GLOBAL_SCALE),
        (int)(b->height * GLOBAL_SCALE)
    };

    return (recA.x < recB.x + recB.w &&
        recA.x + recA.w > recB.x &&
        recA.y < recB.y + recB.h &&
        recA.y + recA.h > recB.y);
}