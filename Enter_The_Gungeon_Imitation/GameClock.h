#pragma once
#include <SDL.h>

// 촬영용 일시정지 시간을 제외한 게임 시간(ms). 메인 루프의 프레임 제한은 SDL 실시간 사용.
class GameClock {
public:
    static Uint32 Now() {
        return (paused ? pauseStarted : SDL_GetTicks()) - pausedDuration;
    }

    static bool IsPaused() { return paused; }

    static void SetPaused(bool value) {
        if (value == paused) return;
        const Uint32 realTime = SDL_GetTicks();
        if (value) pauseStarted = realTime;
        else pausedDuration += realTime - pauseStarted;
        paused = value;
    }

    static void Reset() {
        paused = false;
        pauseStarted = 0;
        pausedDuration = 0;
    }

private:
    inline static bool paused = false;
    inline static Uint32 pauseStarted = 0;
    inline static Uint32 pausedDuration = 0;
};
