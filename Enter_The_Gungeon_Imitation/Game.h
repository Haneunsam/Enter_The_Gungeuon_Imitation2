#pragma once
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <vector>
#include <string>
#include "Player.h"
#include "Enemy.h"
#include "Map.h"

// ★ 1. 게임의 3가지 상태를 정의합니다.
enum class GameState {
    MENU,
    PLAYING,
    GAMEOVER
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

private:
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
    GameState currentState;
    SDL_Texture* menuBackgroundTexture; // 메인화면 배경 이미지

    // ★ 3. 헬퍼 함수
    void ResetGame(); // 게임 재시작 시 맵/플레이어/적 초기화
    void RenderTextCentered(const std::string& text, int x, int y, SDL_Color color); // 중앙 정렬 텍스트 렌더링

    bool CheckCollision(GameObject* a, GameObject* b);
};