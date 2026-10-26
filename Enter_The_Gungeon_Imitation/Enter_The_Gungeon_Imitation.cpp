#define SDL_MAIN_HANDLED
#include "Game.h"
#include "Define.h"
#include <cstdlib>
#include <ctime>

Game* game = nullptr;

int main(int argc, char* args[]) {
    // 프레임당 처리 시간을 SDL 실시간으로 측정해 최대 60FPS로 제한

    srand((unsigned int)time(NULL));
    const int FPS = 60;
    const int frameDelay = 1000 / FPS;
    Uint32 frameStart;
    int frameTime;

    game = new Game();

    game->init("Enter the Gungeon Clone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, false);

    while (game->running()) {
        frameStart = SDL_GetTicks();

        game->handleEvents();
        game->update();
        game->render();

        frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime) {
            SDL_Delay(frameDelay - frameTime);
        }
    }

    game->clean();
    delete game;
    game = nullptr;
    return 0;
}