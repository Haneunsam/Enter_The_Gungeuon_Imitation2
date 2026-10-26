#pragma once
#include "Define.h"
#include "Vector2D.h"
#include <SDL.h>
#include <SDL_image.h>
#include <vector>   // ★ 추가: std::vector를 사용하기 위해 필요합니다.

// A* 길찾기를 위한 노드 구조체
struct Node {
    int x, y;
    int g, h, f;
    Node* parent;
    Node(int x, int y, Node* p = nullptr) : x(x), y(y), parent(p), g(0), h(0), f(0) {}
};

class Map {
public:
    Map(SDL_Renderer* ren);
    void InitializeDecorations();
    ~Map();

    void DrawMap();

    // 물리 및 시야 체크
    void ResolveEntityWallCollisions(float& posX, float& posY, float hitboxW, float hitboxH, bool isRolling = false) const;
    bool HasLineOfSight(Vector2D start, Vector2D end) const;
    bool IsWallAt(float px, float py) const;

    // ★ 추가: 총알은 구덩이를 통과하도록 전용 함수 생성
    bool IsBulletBlocked(float px, float py) const;

    int GetTileType(int col, int row) const {
        if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) return 1;
        return mapArray[row][col];
    }

    // ★ 핵심 추가: 이 선언이 없으면 Map.cpp에서 Map::FindPath를 구현할 때 오류가 납니다.
    std::vector<Vector2D> FindPath(Vector2D startPos, Vector2D targetPos);

    void LoadRewardRoom();

    void LoadBossRoom();

private:
    friend struct GameRegressionTests;
    void GatherWallWorldRects(int col, int row, SDL_Rect rects[2], int& count) const;

    SDL_Renderer* renderer;
    SDL_Texture* tileTexture;

    SDL_Rect srcRect, destRect;

    // 타일맵 배열
    int mapArray[ROOM_TILES_H][ROOM_TILES_W];
    int decorationMap[ROOM_TILES_H][ROOM_TILES_W]; // 0: 없음, 1~4: 깨진 타일 종류
};
