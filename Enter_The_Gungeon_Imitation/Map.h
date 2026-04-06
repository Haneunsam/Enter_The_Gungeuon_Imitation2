#pragma once
#include "Define.h"
#include <SDL.h>
#include <SDL_image.h>

class Map {
public:
    Map(SDL_Renderer* ren);
    ~Map();

    void DrawMap(); // 맵을 화면에 그리는 함수

    // 월드 AABB(스프라이트 히트박스)가 DrawMap에서 쓰는 벽 dst와 같은 크기·오프셋으로 막힘
    void ResolveEntityWallCollisions(float& posX, float& posY, float hitboxW, float hitboxH) const;

private:
    // 타일당 최대 2개(아래 모서리 = 옆벽 + 아래벽 띠)
    void GatherWallWorldRects(int col, int row, SDL_Rect rects[2], int& count) const;

    SDL_Renderer* renderer;
    SDL_Texture* tileTexture; // walls_floor.png 이미지를 담을 변수

    SDL_Rect srcRect, destRect;

    // 타일맵 배열 (일단 20x15 크기의 방을 가정해 보겠습니다)
    // 0: 바닥, 1: 벽
    int mapArray[ROOM_TILES_H][ROOM_TILES_W];
};