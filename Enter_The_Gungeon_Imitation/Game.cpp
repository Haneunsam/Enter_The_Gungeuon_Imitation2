#include "Define.h"
#include "Game.h"
#include "InputManager.h"
#include <iostream>
#include <cstdlib>
#include <ctime>  

SDL_Rect Game::camera = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };

Game::Game()
    : isRunning(false), window(nullptr), renderer(nullptr), gameMap(nullptr), player(nullptr), lastTime(0), uiTexture(nullptr) {
}
Game::~Game() {}

void Game::init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen) {
    SDL_SetMainReady();
    int flags = fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

    if (TTF_Init() == -1) {
        std::cout << "TTF 초기화 실패!" << std::endl;
    }

    // ⭕ 수정: 윈도우 기본 폰트 폴더에 있는 파일 경로를 직접 지정합니다! (역슬래시 2개 주의)
    mainFont = TTF_OpenFont("C:\\Windows\\Fonts\\consola.ttf", 24);

    // ★ 추가: 만약 폰트를 못 찾으면 콘솔창에 이유를 띄워주는 에러 체크 코드
    if (!mainFont) {
        std::cout << "폰트 로드 실패!: " << TTF_GetError() << std::endl;
    }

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

    // -------------------------------------------------------------
    // ★ 플레이어 안전 스폰: 바닥(0) 타일을 찾을 때까지 무한 루프
    // -------------------------------------------------------------
    float startX, startY;
    bool isSafe = false;

    while (!isSafe) {
        // 맵 전체 범위 내에서 랜덤 좌표 생성
        startX = static_cast<float>(rand() % (ROOM_WIDTH - 200) + 100);
        startY = static_cast<float>(rand() % (ROOM_HEIGHT - 200) + 100);

        // 해당 위치가 바닥(0)인지 확인 (벽이나 구덩이가 아니어야 함)
        if (gameMap->IsWallAt(startX, startY) == false) {
            isSafe = true;
        }
    }

    player = new Player("The Robot.png", renderer, startX, startY);
    player->SetMap(gameMap);

    // -------------------------------------------------------------
    // ★ 적 스폰 (플레이어와 최소 400픽셀 이상 거리 유지)
    // -------------------------------------------------------------
    for (int i = 0; i < 5; ++i) {
        float randX, randY, distToPlayer;
        bool isOnWall = true;

        do {
            randX = 100.0f + static_cast<float>(rand() % (ROOM_WIDTH - 200));
            randY = 100.0f + static_cast<float>(rand() % (ROOM_HEIGHT - 200));

            float dx = randX - startX; // 새로 뽑은 플레이어 위치 기준
            float dy = randY - startY;
            distToPlayer = std::sqrt(dx * dx + dy * dy);

            isOnWall = gameMap->IsWallAt(randX, randY);

        } while (distToPlayer < 400.0f || isOnWall);

        Enemy* newEnemy = new Enemy("Enemies - Bullet Kin.png", renderer, randX, randY);
        newEnemy->SetMap(gameMap);
        enemies.push_back(newEnemy);
    }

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
        Game::camera.x = static_cast<int>(player->position.x + (player->width * GLOBAL_SCALE) / 2 - (Game::camera.w / 2));
        Game::camera.y = static_cast<int>(player->position.y + (player->height * GLOBAL_SCALE) / 2 - (Game::camera.h / 2));
    }

    if (Game::camera.x < 0) Game::camera.x = 0;
    if (Game::camera.y < 0) Game::camera.y = 0;
    if (Game::camera.x > ROOM_WIDTH - Game::camera.w) Game::camera.x = ROOM_WIDTH - Game::camera.w;
    if (Game::camera.y > ROOM_HEIGHT - Game::camera.h) Game::camera.y = ROOM_HEIGHT - Game::camera.h;

    if (player) {
        for (auto e : enemies) {
            e->Update(deltaTime, player->CalculateWorldCenter());
        }
    }

    // -------------------------------------------------------------
    // ★ 3-1. 충돌 판정 (플레이어 총알 -> 적'들')
    // -------------------------------------------------------------
    if (player) {
        for (auto b : player->GetBullets()) {
            for (auto e : enemies) {
                // 죽은 적은 때릴 수 없음
                if (e->IsAlive() && CheckCollision(b, e)) {
                    e->TakeDamage(b->GetDamage(), b->velocity);
                    b->Destroy();
                    break; // 총알 하나는 한 명만 때리고 소멸 (관통이 아니라면!)
                }
            }
        }
    }

    // -------------------------------------------------------------
    // ★ 3-2. 충돌 판정 (적'들'의 총알 -> 플레이어)
    // -------------------------------------------------------------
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

    // -------------------------------------------------------------
    // ★ 3-3. 몸통 박치기 판정
    // -------------------------------------------------------------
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

    // -------------------------------------------------------------
    // ★ 4. 적 사망 처리 (벡터에서 안전하게 삭제하기)
    // -------------------------------------------------------------
    for (auto it = enemies.begin(); it != enemies.end(); ) {
        if ((*it)->IsDead()) { // 시체 유지가 끝났는지 확인
            std::cout << "적 시체 정리 완료!" << std::endl;
            delete* it; // 메모리 해제
            it = enemies.erase(it); // 가방에서 빼버리고 다음 사람 가리키기
        }
        else {
            ++it; // 살아있으면 다음 적으로 패스
        }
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
    for (auto e : enemies) {
        e->Render(renderer);
    }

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

    // ---------------------------------------------------------
    // ★ 모든 월드 오브젝트를 다 그린 후 맨 마지막에 UI를 덮어씌웁니다!
    // ---------------------------------------------------------
    if (player && mainFont) {
        player->RenderUI(renderer, mainFont);
    }

    SDL_RenderPresent(renderer);
}

void Game::clean() {
    if (player) delete player;
    if (gameMap) delete gameMap;
    for (auto e : enemies) {
        delete e;
    }
    enemies.clear();

    player = nullptr;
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
    if (!a || !b) return false;

    // 렌더링용 destRect 대신, 월드 좌표(position)를 기준으로 히트박스 생성
    // GLOBAL_SCALE을 곱해줘야 실제 크기와 맞습니다.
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

    // AABB 충돌 알고리즘
    return (recA.x < recB.x + recB.w &&
        recA.x + recA.w > recB.x &&
        recA.y < recB.y + recB.h &&
        recA.y + recA.h > recB.y);
}

