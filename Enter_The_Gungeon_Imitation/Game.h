#pragma once
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <vector>
#include <string>
#include "Player.h"
#include "Enemy.h"
#include "Map.h"
#include "Item.h"
#include "Boss.h"

// ★ 1. 게임의 3가지 상태를 정의합니다.
enum class GameState {
    MENU,
    PLAYING,
    GAMEOVER,
    ENDING
};

class Game {
public:
    Game();
    ~Game();

    static SDL_Rect camera;

    void init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen);
    void handleEvents();
    void update();
    void render();
    void clean();
    bool running() { return isRunning; }

    // 공포탄 파동 이펙트용 변수
    bool isBlankEffectActive = false;
    float currentBlankRadius = 0.0f;
    float maxBlankRadius = 400.0f;  // 공포탄의 최대 범위 (픽셀)
    Vector2D blankCenterPos;        // 공포탄이 터진 중심 위치

private:
    friend struct GameRegressionTests;
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    Map* gameMap;
    Player* player;
    std::vector<Enemy*> enemies;
    Uint32 lastTime;
    TTF_Font* mainFont = nullptr;

    SDL_Texture* uiTexture;

    // ★ 2. 상태 제어용 변수
    GameState currentState = GameState::MENU;
    SDL_Texture* menuBackgroundTexture; // 메인화면 배경 이미지
   
    // ★ 3. 헬퍼 함수
    void ResetGame(); // 게임 재시작 시 맵/플레이어/적 초기화
    void RenderTextCentered(const std::string& text, int x, int y, SDL_Color color); // 중앙 정렬 텍스트 렌더링

    bool CheckCollision(GameObject* a, GameObject* b);

    // ==========================================
    // ★ 추가된 보상방, 포탈, 아이템 시스템 변수들
    // ==========================================
    int currentStage = 0; // 0 = 일반 전투방, 1 = 보상방, 2 = 보스방
    bool isPortalActive = false;
    SDL_Rect portalRect = {};

    std::vector<Item*> items; // 땅에 떨어진 아이템들

    void EnterRewardRoom(); // 보상방으로 이동하는 함수

    // ★ 2. 보스 관련 변수 및 함수 추가
    Boss* boss = nullptr;
    void EnterBossRoom();

    //충돌 및 상호작용 로직을 전담할 외부 함수
    void HandleCollisions(float deltaTime);
};
