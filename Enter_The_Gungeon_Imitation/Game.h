#pragma once
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <vector>
#include "Player.h"
#include "Enemy.h"
#include "Map.h"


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

    // ★ 추가: 두 오브젝트(플레이어, 적, 총알 등)가 부딪혔는지 검사해주는 함수
    bool CheckCollision(GameObject* a, GameObject* b);
};