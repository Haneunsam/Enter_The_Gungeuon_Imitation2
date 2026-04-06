#define SDL_MAIN_HANDLED
#include "Game.h"
#include "Define.h"
#include <cstdlib> // ★ rand, srand 사용
#include <ctime>   // ★ time 사용

Game* game = nullptr;

int main(int argc, char* args[]) {
    // 프레임 제한용 변수들 (기존에 쓰시던 구조 그대로 두시면 됩니다)

    srand((unsigned int)time(NULL));
    const int FPS = 60;
    const int frameDelay = 1000 / FPS;
    Uint32 frameStart;
    int frameTime;

    game = new Game();

    // ★ 여기서 해상도를 1280 x 720으로 시원하게 키워줍니다! (이름, X좌표, Y좌표, 너비, 높이, 전체화면여부)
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