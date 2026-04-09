#include "Define.h"
#include "Game.h"
#include "InputManager.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <algorithm>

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

    currentStage = 0;
    isPortalActive = false;

    lastTime = SDL_GetTicks();
}

// ★ 새 게임을 시작하거나 재시작할 때 모든 것을 초기화하는 함수
void Game::ResetGame() {
    // 1. 기존 데이터 정리 (메모리 누수 방지)
    if (player) { delete player; player = nullptr; }
    for (auto e : enemies) { delete e; }
    enemies.clear();
    if (gameMap) { delete gameMap; gameMap = nullptr; }
    if (boss) { delete boss; boss = nullptr; }

    // 2. 맵 새로 생성
    gameMap = new Map(renderer);

    // 3. 플레이어 안전 스폰 (벽이나 구덩이가 아닌 곳)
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

    // =========================================================
    // ★ 4. 적 스폰 (7 ~ 10 마리 랜덤 생성)
    // =========================================================
    int numEnemies = 7 + (rand() % 4); // 7 더하기 (0~3) = 7, 8, 9, 10

    for (int i = 0; i < numEnemies; ++i) {
        float randX, randY, distToPlayer;
        bool isOnWall = true;

        do {
            randX = 100.0f + static_cast<float>(rand() % (ROOM_WIDTH - 200));
            randY = 100.0f + static_cast<float>(rand() % (ROOM_HEIGHT - 200));
            float dx = randX - startX;
            float dy = randY - startY;
            distToPlayer = std::sqrt(dx * dx + dy * dy);

            // 맵의 벽이나 장애물 위에 스폰되지 않도록 체크
            isOnWall = gameMap->IsWallAt(randX, randY);
        } while (distToPlayer < 400.0f || isOnWall); // 플레이어와 너무 가깝거나 벽이면 다시 뽑기

        Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", renderer, randX, randY);
        newEnemy->SetMap(gameMap);
        enemies.push_back(newEnemy);
    }

    // 아이템 청소
    for (auto item : items) {
        delete item;
    }
    items.clear();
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

        // 1. 플레이어 업데이트 및 카메라 추적
        if (player) {
            player->Update(deltaTime);
            Game::camera.x = static_cast<int>(player->position.x + (player->width * GLOBAL_SCALE) / 2 - (Game::camera.w / 2));
            Game::camera.y = static_cast<int>(player->position.y + (player->height * GLOBAL_SCALE) / 2 - (Game::camera.h / 2));
        }

        // 카메라 화면 밖 이탈 방지
        if (Game::camera.x < 0) Game::camera.x = 0;
        if (Game::camera.y < 0) Game::camera.y = 0;
        if (Game::camera.x > ROOM_WIDTH - Game::camera.w) Game::camera.x = ROOM_WIDTH - Game::camera.w;
        if (Game::camera.y > ROOM_HEIGHT - Game::camera.h) Game::camera.y = ROOM_HEIGHT - Game::camera.h;

        // 2. 적 & 보스 AI 업데이트
        if (player) {
            for (auto e : enemies) {
                e->Update(deltaTime, player->GetWorldCenter(), enemies); // ★ Calculate 대신 GetWorldCenter 사용
            }
        }
        if (boss) {
            boss->Update(deltaTime, player->GetWorldCenter(), enemies);  // ★ 여기도 변경
        }

        // =========================================================
        // ★ 3. 길었던 충돌 및 이벤트 처리는 외부 함수로 던져버립니다!
        // =========================================================
        HandleCollisions(deltaTime);

        // =========================================================

        // 4. 아이템 업데이트 (애니메이션 등)
        for (auto it = items.begin(); it != items.end(); ) {
            (*it)->Update(deltaTime, player);
            if ((*it)->IsCollected()) {
                delete* it;
                it = items.erase(it);
            }
            else {
                ++it;
            }
        }

        // 5. 시체 청소 (적 & 보스)
        for (auto it = enemies.begin(); it != enemies.end(); ) {
            if ((*it)->IsDead()) {
                delete* it;
                it = enemies.erase(it);
            }
            else {
                ++it;
            }
        }

        // ==========================================================
        // ★ 보스 사망 체크 및 쫄몹 전멸 기능 복구
        // ==========================================================
        if (boss) {
            // 보스의 체력이 0이 되는 순간 쫄몹들은 미리 전멸시킵니다.
            if (boss->IsDead()) {
                for (auto e : enemies) {
                    if (!e->IsDead()) e->TakeDamage(9999.0, { 0, 0 });
                }
            }

            // 사망 애니메이션이 완전히 끝나면 보스를 삭제합니다.
            if (boss->IsFullyDead()) {
                delete boss;
                boss = nullptr;
                std::cout << "보스 처치 완료!! YOU WIN!!" << std::endl;

                // TODO: 엔딩 크레딧이나 로비로 돌아가는 로직 추가 가능
            }
        }

        // 6. 플레이어 사망 체크
        if (player && player->GetHP() <= 0) {
            currentState = GameState::GAMEOVER;
        }
    }
}

// =========================================================================
// ★ 밖으로 빼낸 충돌 전담 함수 구현부 (Game.cpp 맨 아래쪽에 추가하세요)
// =========================================================================
void Game::HandleCollisions(float deltaTime) {
    if (!player) return;

    // [1] 플레이어 총알 -> 적 피격 (관통 및 폭발)
    for (auto b : player->GetBullets()) {
        for (auto e : enemies) {
            if (e->IsAlive() && CheckCollision(b, e)) {
                if (b->canPierce) {
                    if (std::find(b->hitEnemies.begin(), b->hitEnemies.end(), e) != b->hitEnemies.end()) continue;
                    b->hitEnemies.push_back(e);
                }

                e->TakeDamage(b->GetDamage(), b->velocity);

                if (b->isExplosive) {
                    for (auto other_e : enemies) {
                        if (other_e == e || !other_e->IsAlive()) continue;
                        float dist = (other_e->GetWorldCenter() - b->GetPosition()).Length();
                        if (dist <= b->explosionRadius) {
                            other_e->TakeDamage(b->GetDamage() * 0.6f, (other_e->GetWorldCenter() - b->GetPosition()).Normalized());
                        }
                    }
                    if (boss && !boss->IsDead()) {
                        float bossDist = (boss->GetWorldCenter() - b->GetPosition()).Length();
                        if (bossDist <= b->explosionRadius) boss->TakeDamage(b->GetDamage() * 0.6f);
                    }
                    b->Destroy();
                    break;
                }

                if (!b->canPierce) {
                    b->Destroy();
                    break;
                }
            }
        }
    }

    // [2] 적 총알 -> 플레이어 피격
    if (!player->IsRolling()) {
        for (auto e : enemies) {
            for (auto b : e->GetBullets()) {
                if (CheckCollision(b, player)) {
                    player->TakeDamage(1);
                    b->Destroy();
                }
            }
            // 적 몸통 박치기
            if (e->IsAlive() && CheckCollision(player, e)) {
                if (player->IsRolling()) {
                    Vector2D knockbackDir = e->GetWorldCenter() - player->GetWorldCenter();
                    e->TakeDamage(1.0, knockbackDir);
                }
                else {
                    player->TakeDamage(1);
                }
            }
        }
    }

    // [3] 보스 충돌 로직
    if (boss && !boss->IsDead()) {
        // 플레이어 총알 -> 보스
        for (auto b : player->GetBullets()) {
            if (CheckCollision(b, boss)) {
                if (b->canPierce) {
                    if (b->hasHitBoss) continue;
                    b->hasHitBoss = true;
                }

                boss->TakeDamage(b->GetDamage());

                if (b->isExplosive) {
                    for (auto e : enemies) {
                        if (!e->IsAlive()) continue;
                        float dist = (e->GetWorldCenter() - b->GetPosition()).Length();
                        if (dist <= b->explosionRadius) {
                            e->TakeDamage(b->GetDamage() * 0.6f, (e->GetWorldCenter() - b->GetPosition()).Normalized());
                        }
                    }
                    b->Destroy();
                }
                else if (!b->canPierce) {
                    b->Destroy();
                }
            }
        }

        // 보스 총알 & 몸통 박치기 -> 플레이어
        if (!player->IsRolling()) {
            for (auto b : boss->GetBullets()) {
                if (CheckCollision(b, player)) {
                    player->TakeDamage(1);
                    b->Destroy();
                }
            }
            if (CheckCollision(player, boss)) {
                player->TakeDamage(1);
            }
        }
    }

    // [4] 포탈 생성 및 상호작용
    if (currentStage == 0 && enemies.empty() && !isPortalActive) {
        isPortalActive = true;
        portalRect = { ROOM_WIDTH / 2 - 32, ROOM_HEIGHT / 2 - 32, 64, 64 };
    }

    if (isPortalActive) {
        SDL_Rect pRect = player->GetDestRect();
        if (SDL_HasIntersection(&pRect, &portalRect)) {
            if (currentStage == 0) EnterRewardRoom();
            else if (currentStage == 1) EnterBossRoom();
        }
    }

    // [5] 아이템 상호작용 (가장 가까운 아이템 포커싱)
    Item* closestItem = nullptr;
    float minInteractionDist = 60.0f;
    for (auto item : items) {
        item->SetFocus(false);
        float dist = (player->GetWorldCenter() - item->GetPosition()).Length();
        if (dist < minInteractionDist) {
            if (!closestItem || dist < (player->GetWorldCenter() - closestItem->GetPosition()).Length()) {
                closestItem = item;
            }
        }
    }
    if (closestItem) closestItem->SetFocus(true);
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
    if (currentState == GameState::PLAYING || currentState == GameState::GAMEOVER) {
        if (gameMap) gameMap->DrawMap();

        // ★ 1. 포탈 그리기 (카메라 좌표 적용)
        if (isPortalActive) {
            SDL_Rect renderPortal = {
                portalRect.x - Game::camera.x,
                portalRect.y - Game::camera.y,
                portalRect.w,
                portalRect.h
            };
            SDL_SetRenderDrawColor(renderer, 150, 0, 255, 255); // 신비로운 보라색
            SDL_RenderFillRect(renderer, &renderPortal);
        }

        // ★ 2. 바닥에 떨어진 아이템 그리기
        for (auto item : items) {
            item->Render(renderer);
        }

        for (auto e : enemies) e->Render(renderer);
        if (boss) boss->Render(renderer);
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

        // =========================================================
        // ★ 보스 체력바 UI 그리기
        // =========================================================
        if (boss && !boss->IsDead()) {
            int barWidth = WINDOW_WIDTH - 200; // 양옆 100픽셀씩 여백
            int barHeight = 24;                // 체력바 두께
            int barX = 100;                    // 시작 X 좌표
            int barY = WINDOW_HEIGHT - 60;     // 화면 맨 아래쪽 배치

            // 1. 까만색 테두리
            SDL_Rect borderRect = { barX - 4, barY - 4, barWidth + 8, barHeight + 8 };
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderFillRect(renderer, &borderRect);

            // 2. 어두운 빨간색 배경 (깎인 체력 부분)
            SDL_Rect bgRect = { barX, barY, barWidth, barHeight };
            SDL_SetRenderDrawColor(renderer, 60, 10, 10, 255);
            SDL_RenderFillRect(renderer, &bgRect);

            // 3. 밝은 빨간색 현재 체력 바
            float hpRatio = (float)boss->GetHP() / boss->GetMaxHP();
            if (hpRatio < 0) hpRatio = 0.0f; // 음수 방지
            SDL_Rect fgRect = { barX, barY, (int)(barWidth * hpRatio), barHeight };
            SDL_SetRenderDrawColor(renderer, 220, 20, 20, 255);
            SDL_RenderFillRect(renderer, &fgRect);

            // 4. 보스 이름 텍스트 (체력바 바로 위에 중앙 정렬)
            RenderTextCentered("BOSS", WINDOW_WIDTH / 2, barY - 20, { 255, 255, 255, 255 });
        }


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
    for (auto item : items) {
        delete item;
    }
    items.clear();

    if (boss) { delete boss; boss = nullptr; }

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

void Game::EnterRewardRoom() {
    currentStage = 1;

    // ★ 핵심 수정: 보스방으로 갈 수 있게 포탈을 다시 켜두고 위치를 위쪽으로 옮깁니다!
    isPortalActive = true;
    portalRect = { ROOM_WIDTH / 2 - 32, 100, 64, 64 };

    // 1. 맵 배열을 보상방 데이터로 덮어씌웁니다!
    if (gameMap) {
        gameMap->LoadRewardRoom();
    }

    // 2. 플레이어를 뚫려있는 입구(아래쪽)로 순간이동
    player->position.x = ROOM_WIDTH / 2.0f;
    player->position.y = ROOM_HEIGHT - 100.0f;

    // 3. 아이템 3개 스폰 (탄약, 온전한 하트, 반쪽 하트)
    if (uiTexture) {
        items.push_back(new Item(uiTexture, ROOM_WIDTH / 2.0f - 100.0f, ROOM_HEIGHT / 2.0f, ItemType::AMMO));
        items.push_back(new Item(uiTexture, ROOM_WIDTH / 2.0f, ROOM_HEIGHT / 2.0f, ItemType::FULL_HEART));
        items.push_back(new Item(uiTexture, ROOM_WIDTH / 2.0f + 100.0f, ROOM_HEIGHT / 2.0f, ItemType::HALF_HEART));
    }
}

// ★ 추가: 보스방 진입 함수
void Game::EnterBossRoom() {
    currentStage = 2; // 스테이지 2 (보스전)
    isPortalActive = false; // 이제 포탈 닫기

    if (gameMap) gameMap->LoadBossRoom(); // Map.h에 추가하신 프리셋 로드

    player->position.x = ROOM_WIDTH / 2.0f;
    player->position.y = ROOM_HEIGHT - 100.0f;

    // 아이템 청소
    for (auto item : items) delete item;
    items.clear();

    // ★ 보스 스폰! (방 정중앙)
    boss = new Boss("Bosses - Shades.png", renderer, ROOM_WIDTH / 2.0f - 14, ROOM_HEIGHT / 2.0f - 50);
    boss->SetMap(gameMap);

    std::cout << "보스 방 진입! 전투 시작!" << std::endl;
}