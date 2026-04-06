#include "Map.h"
#include "Define.h"
#include "Game.h"
#include <iostream>

namespace {
// DrawMap의 타입 2·3·4 벽과 동일해야 함 (세로 벽 두께, 아래벽 y 보정)
constexpr int kSideWallThickness = 30;
constexpr int kBottomWallYOffset = 8;

SDL_Rect BottomWallBarWorldRect(int wx, int wy) {
    const int offset = (TILE_PIXEL / 2) - (kSideWallThickness / 2);
    const int ax = wx + offset;
    const int ay = wy + offset + kBottomWallYOffset;
    const int cx = ax + kSideWallThickness / 2;
    const int cy = ay + TILE_PIXEL / 2;
    return { cx - TILE_PIXEL / 2, cy - kSideWallThickness / 2, TILE_PIXEL, kSideWallThickness };
}
} // namespace

Map::Map(SDL_Renderer* ren) : renderer(ren), tileTexture(nullptr) {

    // ★ 타일 이미지 불러오기 (walls_floor.png)
    SDL_Surface* tempSurface = IMG_Load("walls_floor.png");
    if (tempSurface) {
        tileTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);
        SDL_FreeSurface(tempSurface);
    }
    else {
        tileTexture = nullptr;
        std::cout << "타일 이미지 로드 실패!" << std::endl;
    }

    // ★ 임시 맵 디자인 (0: 바닥, 1: 벽)
    // 화면 테두리는 1(벽), 내부는 0(바닥)으로 채웠습니다.
    // ★ 왼쪽 줄을 3에서 4로 바꿨습니다!
    int tempMap[ROOM_TILES_H][ROOM_TILES_W] = {
        {5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,5},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
        {6,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,6}
    };

    // tempMap의 내용을 mapArray로 복사
    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            mapArray[row][col] = tempMap[row][col];
        }
    }

    destRect.w = TILE_PIXEL;
    destRect.h = TILE_PIXEL;
}

Map::~Map() {
    if (tileTexture) SDL_DestroyTexture(tileTexture);
}

void Map::GatherWallWorldRects(int col, int row, SDL_Rect rects[2], int& count) const {
    count = 0;
    const int type = mapArray[row][col];
    const int wx = col * TILE_PIXEL;
    const int wy = row * TILE_PIXEL;

    switch (type) {
    case 0:
        return;
    case 1:
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        return;
    case 2:
        rects[count++] = BottomWallBarWorldRect(wx, wy);
        return;
    case 3:
        rects[count++] = { wx + TILE_PIXEL - kSideWallThickness, wy, kSideWallThickness, TILE_PIXEL };
        return;
    case 4:
        rects[count++] = { wx, wy, kSideWallThickness, TILE_PIXEL };
        return;
    case 5:
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        return;
    case 6: {
        // 아래 모서리: 셀 전체 막지 않음 — 옆면(타입 4/3과 동일 두께) + 아래벽 가로 띠만
        rects[count++] = BottomWallBarWorldRect(wx, wy);
        if (col == 0) {
            rects[count++] = { wx, wy, kSideWallThickness, TILE_PIXEL };
        }
        else if (col == ROOM_TILES_W - 1) {
            rects[count++] = { wx + TILE_PIXEL - kSideWallThickness, wy, kSideWallThickness, TILE_PIXEL };
        }
        return;
    }
    default:
        return;
    }
}

void Map::ResolveEntityWallCollisions(float& posX, float& posY, float hitboxW, float hitboxH) const {
    const int iw = static_cast<int>(hitboxW);
    const int ih = static_cast<int>(hitboxH);

    for (int iter = 0; iter < 16; ++iter) {
        SDL_Rect p = { static_cast<int>(posX), static_cast<int>(posY), iw, ih };
        bool separated = false;

        for (int row = 0; row < ROOM_TILES_H && !separated; ++row) {
            for (int col = 0; col < ROOM_TILES_W && !separated; ++col) {
                SDL_Rect wallRects[2];
                int nWalls = 0;
                GatherWallWorldRects(col, row, wallRects, nWalls);
                for (int wi = 0; wi < nWalls && !separated; ++wi) {
                    const SDL_Rect& wall = wallRects[wi];
                    if (!SDL_HasIntersection(&p, &wall)) continue;

                    const int overlapLeft = (p.x + p.w) - wall.x;
                    const int overlapRight = (wall.x + wall.w) - p.x;
                    const int overlapTop = (p.y + p.h) - wall.y;
                    const int overlapBottom = (wall.y + wall.h) - p.y;
                    const int minH = (overlapLeft < overlapRight) ? overlapLeft : overlapRight;
                    const int minV = (overlapTop < overlapBottom) ? overlapTop : overlapBottom;

                    if (minH < minV) {
                        if (p.x + p.w / 2 < wall.x + wall.w / 2) posX -= static_cast<float>(overlapLeft);
                        else posX += static_cast<float>(overlapRight);
                    }
                    else {
                        if (p.y + p.h / 2 < wall.y + wall.h / 2) posY -= static_cast<float>(overlapTop);
                        else posY += static_cast<float>(overlapBottom);
                    }
                    separated = true;
                }
            }
        }

        if (!separated) break;
    }
}

void Map::DrawMap() {
    if (!tileTexture) return;

    int type = 0;
    int cornerCount = 0;

    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            type = mapArray[row][col];

            // ---------------------------------------------------------
            // ★ 1. 무조건 바닥을 먼저 베이스로 깝니다! (틈새 방지 핵심)
            // ---------------------------------------------------------
            destRect.w = TILE_PIXEL;
            destRect.h = TILE_PIXEL;
            destRect.x = (col * TILE_PIXEL) - Game::camera.x;
            destRect.y = (row * TILE_PIXEL) - Game::camera.y;

            // 바닥 이미지 좌표 (0번 타입)
            srcRect = { 5, 151, 38, 29 };
            SDL_RenderCopy(renderer, tileTexture, &srcRect, &destRect);

            // ---------------------------------------------------------
            // ★ 2. 그 위에 벽 타입(1~4)이 있다면 '추가로' 덮어씌워 그립니다.
            // ---------------------------------------------------------
            if (type == 0) continue; // 바닥만 있는 칸은 여기서 끝!

            double rotationAngle = 0.0;
            SDL_RendererFlip flip = SDL_FLIP_NONE;

            if (type == 1) { // 위벽
                // 원본 35x41 적용
                srcRect = { 5, 38, 35, 41 }; // (예시 좌표, 실제 35x41 위치로 수정)
                // 코너·셀 크기는 TILE_PIXEL과 맞춤
            }
            else if (type == 2) { // 아래벽
                srcRect = { 178, 240, 8, 36 }; // 세로 36 적용
                rotationAngle = 90.0;
                flip = SDL_FLIP_NONE;

                destRect.w = kSideWallThickness;
                destRect.h = TILE_PIXEL;

                int offset = (TILE_PIXEL / 2) - (destRect.w / 2);
                destRect.x += offset;
                destRect.y += offset + kBottomWallYOffset;
            }
            else if (type == 3) { // 오른쪽벽
                srcRect = { 178, 240, 8, 36 }; // 세로 36 적용
                destRect.w = kSideWallThickness;
                destRect.h = TILE_PIXEL;
                destRect.x += (TILE_PIXEL - destRect.w);
            }
            else if (type == 4) { // 왼쪽벽
                srcRect = { 178, 240, 8, 36 }; // 세로 36 적용
                flip = SDL_FLIP_HORIZONTAL;
                destRect.w = kSideWallThickness;
                destRect.h = TILE_PIXEL;
                // 왼쪽 끝이므로 x 이동 없음
            }
            else if (type == 5) { // 윗 모서리들
                srcRect = { 52, 4, 30, 30 }; // 원본 30x30
                // destRect는 기본 96x96 유지

                if (cornerCount == 0) {
                    cornerCount++;
                }
                else {
                    flip = SDL_FLIP_HORIZONTAL;
                    cornerCount = 0;
                }
            }
            else if (type == 6) { // 아래 모서리들
                srcRect = { 161, 32, 30, 30 }; // 원본 30x30
                // destRect는 기본 96x96 유지

                if (cornerCount == 0) {
                    cornerCount++;
                }
                else {
                    flip = SDL_FLIP_HORIZONTAL;
                    cornerCount = 0;
                }
            }
            // 벽 그리기 (이미 바닥이 그려진 상태 위에 올라갑니다)
            SDL_RenderCopyEx(renderer, tileTexture, &srcRect, &destRect, rotationAngle, nullptr, flip);
        }
    }
}