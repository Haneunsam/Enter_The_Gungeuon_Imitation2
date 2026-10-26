#include "Map.h"
#include "Define.h"
#include "Game.h"
#include "MapConfig.h"
#include <iostream>
#include <cmath>
#include <algorithm>

// 전처리기 매크로가 없으면 이 파일의 시야 샘플 간격 사용 (Define.h의 constexpr와 별개)
#ifndef ENEMY_SIGHT_CHECK_STEP
#define ENEMY_SIGHT_CHECK_STEP 16.0f 
#endif

namespace {
    constexpr int kSideWallThickness = 30;
    constexpr int kBottomWallYOffset = 8;

    // 90도 회전해 그리는 하단 벽 띠의 월드 영역 (하단 모서리 충돌에도 사용)
    SDL_Rect BottomWallBarWorldRect(int wx, int wy) {
        const int offset = (TILE_PIXEL / 2) - (kSideWallThickness / 2);
        const int ax = wx + offset;
        const int ay = wy + offset + kBottomWallYOffset;
        const int cx = ax + kSideWallThickness / 2;
        const int cy = ay + TILE_PIXEL / 2;
        return { cx - TILE_PIXEL / 2, cy - kSideWallThickness / 2, TILE_PIXEL, kSideWallThickness };
    }
}

Map::Map(SDL_Renderer* ren) : renderer(ren), tileTexture(nullptr) {
    SDL_Surface* tempSurface = IMG_Load("walls_floor.png");
    if (tempSurface) {
        tileTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);
        SDL_FreeSurface(tempSurface);
    }

    // 초기 시작방 로드
    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            mapArray[row][col] = startRoomPreset[row][col];

            // 60% 확률 타일 안 파편 생성 로직
            int decoInfo = 0;
            for (int i = 0; i < 4; i++) {
                if (rand() % 100 < 60) decoInfo |= (1 << i);
            }
            decorationMap[row][col] = decoInfo;
        }
    }
}

Map::~Map() {
    if (tileTexture) SDL_DestroyTexture(tileTexture);
}

// 방 로드 시 파편 데이터를 초기화하는 헬퍼 함수
void Map::InitializeDecorations() {
    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            int decoInfo = 0;
            for (int i = 0; i < 4; i++) {
                if (rand() % 100 < 60) decoInfo |= (1 << i);
            }
            decorationMap[row][col] = decoInfo;
        }
    }
}



bool Map::HasLineOfSight(Vector2D start, Vector2D end) const {
    float dx = end.x - start.x;
    float dy = end.y - start.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist < 1.0f) return true;

    // 단위 벡터(방향) 계산
    float unitX = dx / dist;
    float unitY = dy / dist;

    float checkedDist = 0;
    while (checkedDist < dist) {
        // start + (방향 * 거리) 를 수동으로 계산
        float checkX = start.x + (unitX * checkedDist);
        float checkY = start.y + (unitY * checkedDist);

        int col = static_cast<int>(checkX) / TILE_PIXEL;
        int row = static_cast<int>(checkY) / TILE_PIXEL;

        if (col >= 0 && col < ROOM_TILES_W && row >= 0 && row < ROOM_TILES_H) {
            const int type = mapArray[row][col];
            // 구덩이는 시야를 차단하지 않으며 벽 충돌 박스만 검사
            if ((type >= 1 && type <= 6) || type == 8) {
                SDL_Rect wallRects[2];
                int nWalls = 0;
                if (type == 8) {
                    // 중앙 장애물은 타일 전체를 시야 차단 영역으로 사용
                    wallRects[0] = { col * TILE_PIXEL, row * TILE_PIXEL, TILE_PIXEL, TILE_PIXEL };
                    nWalls = 1;
                }
                else {
                    GatherWallWorldRects(col, row, wallRects, nWalls);
                }
                const int px = static_cast<int>(checkX);
                const int py = static_cast<int>(checkY);

                for (int i = 0; i < nWalls; ++i) {
                    const SDL_Rect& r = wallRects[i];
                    if (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h) {
                        return false;
                    }
                }
            }
        }
        checkedDist += ENEMY_SIGHT_CHECK_STEP;
    }
    return true;
}

bool Map::IsWallAt(float px, float py) const {
    int col = static_cast<int>(px) / TILE_PIXEL;
    int row = static_cast<int>(py) / TILE_PIXEL;

    if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) return true;

    SDL_Rect wallRects[2];
    int nWalls = 0;
    GatherWallWorldRects(col, row, wallRects, nWalls);

    const int ipx = static_cast<int>(px);
    const int ipy = static_cast<int>(py);
    constexpr int kAiWallPadding = 0; // 하드 벽 판정은 실제 벽 크기만 사용
    for (int i = 0; i < nWalls; ++i) {
        SDL_Rect r = wallRects[i];
        r.x -= kAiWallPadding;
        r.y -= kAiWallPadding;
        r.w += kAiWallPadding * 2;
        r.h += kAiWallPadding * 2;
        if (ipx >= r.x && ipx < r.x + r.w && ipy >= r.y && ipy < r.y + r.h) {
            return true;
        }
    }
    return false;
}

bool Map::IsBulletBlocked(float px, float py) const {
    int col = (int)px / TILE_PIXEL;
    int row = (int)py / TILE_PIXEL;
    if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) return true;

    const int type = mapArray[row][col];
    if (type == 0 || type == 7) return false; // 바닥/구덩이 통과

    const int ipx = static_cast<int>(px);
    const int ipy = static_cast<int>(py);

    if (type == 5) {
        // 상단 모서리는 이동 충돌과 달리 상단·측면 띠만 탄환 차단
        constexpr int kCornerThickness = 30;
        const int wx = col * TILE_PIXEL;
        const int wy = row * TILE_PIXEL;

        SDL_Rect topBar = { wx, wy, TILE_PIXEL, kCornerThickness };
        SDL_Rect sideBar = { wx, wy, kCornerThickness, TILE_PIXEL };
        if (col == ROOM_TILES_W - 1) {
            sideBar = { wx + TILE_PIXEL - kCornerThickness, wy, kCornerThickness, TILE_PIXEL };
        }

        const bool hitTop = (ipx >= topBar.x && ipx < topBar.x + topBar.w && ipy >= topBar.y && ipy < topBar.y + topBar.h);
        const bool hitSide = (ipx >= sideBar.x && ipx < sideBar.x + sideBar.w && ipy >= sideBar.y && ipy < sideBar.y + sideBar.h);
        return hitTop || hitSide;
    }

    SDL_Rect wallRects[2];
    int nWalls = 0;
    GatherWallWorldRects(col, row, wallRects, nWalls);
    for (int i = 0; i < nWalls; ++i) {
        const SDL_Rect& r = wallRects[i];
        if (ipx >= r.x && ipx < r.x + r.w && ipy >= r.y && ipy < r.y + r.h) {
            return true;
        }
    }

    return false;
}

void Map::GatherWallWorldRects(int col, int row, SDL_Rect rects[2], int& count) const {
    count = 0;
    const int type = mapArray[row][col];
    const int wx = col * TILE_PIXEL;
    const int wy = row * TILE_PIXEL;

    switch (type) {
    case 1:
        // 상단 벽은 타일 전체를 차단
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 8:
        // 중앙 장애물은 타일 전체를 차단
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 7: // 구덩이
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 3: // 오른쪽 벽 (이동 충돌 두께 16픽셀)
        rects[count++] = { wx + TILE_PIXEL - 16, wy, 16, TILE_PIXEL };
        break;

    case 4: // 왼쪽 사이드 벽
        rects[count++] = { wx, wy, 16, TILE_PIXEL };
        break;

    case 5: // 상단 모서리 (타일 전체)
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 6: // 하단 모서리
        rects[count++] = BottomWallBarWorldRect(wx, wy);
        if (col == 0) rects[count++] = { wx, wy, 20, TILE_PIXEL };
        else if (col == ROOM_TILES_W - 1) rects[count++] = { wx + TILE_PIXEL - 20, wy, 20, TILE_PIXEL };
        break;
    }
}

void Map::ResolveEntityWallCollisions(float& posX, float& posY, float hitboxW, float hitboxH, bool isRolling) const {
    const int iw = static_cast<int>(hitboxW);
    const int ih = static_cast<int>(hitboxH);

    // 겹침이 가장 작은 축으로 밀어내고, 여러 벽과의 충돌을 최대 8회 반복해 해결
    for (int iter = 0; iter < 8; ++iter) {
        SDL_Rect p = { static_cast<int>(posX), static_cast<int>(posY), iw, ih };
        bool separated = false;
        // 타일 밖으로 뻗은 벽 충돌 박스를 포함하도록 주변 한 칸까지 검사
        // 밀려난 위치가 다른 타일에 걸칠 수 있으므로 분리할 때마다 검사 범위 재계산
        const int firstCol = std::max(0, static_cast<int>(std::floor(posX / TILE_PIXEL)) - 1);
        const int lastCol = std::min(ROOM_TILES_W - 1, static_cast<int>(std::floor((posX + iw) / TILE_PIXEL)) + 1);
        const int firstRow = std::max(0, static_cast<int>(std::floor(posY / TILE_PIXEL)) - 1);
        const int lastRow = std::min(ROOM_TILES_H - 1, static_cast<int>(std::floor((posY + ih) / TILE_PIXEL)) + 1);

        for (int row = firstRow; row <= lastRow && !separated; ++row) {
            for (int col = firstCol; col <= lastCol && !separated; ++col) {

                int tileType = mapArray[row][col];

                // 구르기 또는 넉백 등 통과가 허용된 상태에서는 구덩이 충돌 생략
                if (tileType == 7 && isRolling) continue;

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

    // 설정 값
    constexpr Uint8 kShadowAlpha = 110;
    const int sOffset = (int)(6 * GLOBAL_SCALE); // 입체감 오프셋 (오른쪽 위 방향)

    // 바닥과 파편 장식 렌더링
    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            destRect = { (col * TILE_PIXEL) - Game::camera.x, (row * TILE_PIXEL) - Game::camera.y, TILE_PIXEL, TILE_PIXEL };

            // 바닥 타일
            srcRect = { 5, 151, 38, 29 };
            SDL_RenderCopy(renderer, tileTexture, &srcRect, &destRect);

            // 파편 장식 (60% 확률 비트 정보 활용)
            int decoInfo = decorationMap[row][col];
            if (mapArray[row][col] != 7 && decoInfo > 0) {
                int srcStep = 16;
                int drawSize = (int)(srcStep * 3);
                int offsets[4][2] = { {0, 0}, {48, 0}, {0, 48}, {48, 48} };
                for (int i = 0; i < 4; i++) {
                    if (decoInfo & (1 << i)) {
                        SDL_Rect decoSrc = { (i % 2) * srcStep, 336 + (i / 2) * srcStep, srcStep, srcStep };
                        SDL_Rect decoDest = {
                            destRect.x + offsets[i][0] + ((col + i) % 4),
                            destRect.y + offsets[i][1] + ((row + i) % 4),
                            drawSize, drawSize
                        };
                        SDL_RenderCopy(renderer, tileTexture, &decoSrc, &decoDest);
                    }
                }
            }
        }
    }

    // 벽 그림자 렌더링
    // 벽 본체보다 그림자를 먼저 그려 벽이 그림자 위에 표시되도록 처리
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, kShadowAlpha);

    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            int type = mapArray[row][col];
            // 상단 벽(1)과 중앙 장애물(8)에 그림자 적용
            if (type == 1 || type == 8) {
                SDL_Rect shadowRect = {
                    (col * TILE_PIXEL) - Game::camera.x + sOffset,
                    (row * TILE_PIXEL) - Game::camera.y - sOffset,
                    TILE_PIXEL, TILE_PIXEL
                };
                SDL_RenderFillRect(renderer, &shadowRect);
            }
        }
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // 그리기 색상 복구

    // 벽 본체와 구덩이 렌더링
    // 행 번호가 큰 아래쪽부터 그리므로 겹친 영역은 위쪽 행이 덮음
    for (int row = ROOM_TILES_H - 1; row >= 0; row--) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            int type = mapArray[row][col];
            if (type == 0) continue;

            destRect = { (col * TILE_PIXEL) - Game::camera.x, (row * TILE_PIXEL) - Game::camera.y, TILE_PIXEL, TILE_PIXEL };

            if (type == 7) { // 구덩이
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderFillRect(renderer, &destRect);
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                continue;
            }

            double rotationAngle = 0.0;
            SDL_RendererFlip flip = SDL_FLIP_NONE;
            SDL_Rect currentDest = destRect;

            if (type == 1 || type == 8) {
                srcRect = { 5, 38, 35, 41 };
            }
            else if (type == 2) {
                srcRect = { 178, 240, 8, 36 };
                rotationAngle = 90.0;
                currentDest.w = kSideWallThickness;
                currentDest.h = TILE_PIXEL;
                int offset = (TILE_PIXEL / 2) - (currentDest.w / 2);
                currentDest.x += offset; currentDest.y += offset + kBottomWallYOffset;
            }
            else if (type == 3) { srcRect = { 178, 240, 8, 36 }; currentDest.w = kSideWallThickness; currentDest.x += (TILE_PIXEL - currentDest.w); }
            else if (type == 4) { srcRect = { 178, 240, 8, 36 }; flip = SDL_FLIP_HORIZONTAL; currentDest.w = kSideWallThickness; }
            else if (type == 5) { srcRect = { 52, 4, 30, 30 }; if (col == ROOM_TILES_W - 1) flip = SDL_FLIP_HORIZONTAL; }
            else if (type == 6) { srcRect = { 161, 32, 30, 30 }; if (col == ROOM_TILES_W - 1) flip = SDL_FLIP_HORIZONTAL; }

            SDL_RenderCopyEx(renderer, tileTexture, &srcRect, &currentDest, rotationAngle, nullptr, flip);
        }
    }
}

std::vector<Vector2D> Map::FindPath(Vector2D startPos, Vector2D targetPos) {
    int startCol = (int)startPos.x / TILE_PIXEL;
    int startRow = (int)startPos.y / TILE_PIXEL;
    int targetCol = (int)targetPos.x / TILE_PIXEL;
    int targetRow = (int)targetPos.y / TILE_PIXEL;

    // 예외 처리
    if (startCol == targetCol && startRow == targetRow) return {};

    const auto isTileBlocked = [this](int col, int row) -> bool {
        if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) return true;
        const float centerX = col * TILE_PIXEL + TILE_PIXEL * 0.5f;
        const float centerY = row * TILE_PIXEL + TILE_PIXEL * 0.5f;
        // 중심과 주변 네 지점으로 통행 여부를 검사해 벽 가까운 경로 제한
        const float probe = 10.0f;
        return IsWallAt(centerX, centerY) ||
            IsWallAt(centerX + probe, centerY) ||
            IsWallAt(centerX - probe, centerY) ||
            IsWallAt(centerX, centerY + probe) ||
            IsWallAt(centerX, centerY - probe);
        };

    // 막힌 목표는 주변 사각 테두리를 넓혀 이동 가능한 타일로 보정
    // 처음 후보가 나온 테두리에서 목표와 가까운 타일 우선, 동률이면 시작점과 가까운 타일 선택
    if (isTileBlocked(targetCol, targetRow)) {
        bool found = false;
        int bestCol = targetCol;
        int bestRow = targetRow;
        float bestTargetDistSq = 1.0e9f;
        float bestStartDistSq = 1.0e9f;
        const int maxRadius = (ROOM_TILES_W > ROOM_TILES_H) ? ROOM_TILES_W : ROOM_TILES_H;

        for (int radius = 1; radius <= maxRadius && !found; ++radius) {
            for (int dy = -radius; dy <= radius; ++dy) {
                for (int dx = -radius; dx <= radius; ++dx) {
                    if (std::abs(dx) != radius && std::abs(dy) != radius) continue;
                    const int col = targetCol + dx;
                    const int row = targetRow + dy;
                    if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) continue;
                    if (isTileBlocked(col, row)) continue;

                    const float targetDx = static_cast<float>(col - targetCol);
                    const float targetDy = static_cast<float>(row - targetRow);
                    const float targetDistSq = targetDx * targetDx + targetDy * targetDy;
                    const float startDx = static_cast<float>(col - startCol);
                    const float startDy = static_cast<float>(row - startRow);
                    const float startDistSq = startDx * startDx + startDy * startDy;

                    if (targetDistSq < bestTargetDistSq ||
                        (targetDistSq == bestTargetDistSq && startDistSq < bestStartDistSq)) {
                        bestTargetDistSq = targetDistSq;
                        bestStartDistSq = startDistSq;
                        bestCol = col;
                        bestRow = row;
                        found = true;
                    }
                }
            }
        }

        if (!found) return {};
        targetCol = bestCol;
        targetRow = bestRow;
    }

    std::vector<Node*> openList;
    std::vector<Node*> closedList;
    std::vector<Node*> allNodes; // 메모리 해제용

    // 시작 노드 생성
    Node* startNode = new Node(startCol, startRow);
    startNode->g = 0;
    startNode->h = (std::abs(startCol - targetCol) + std::abs(startRow - targetRow)) * 10;
    startNode->f = startNode->g + startNode->h;

    openList.push_back(startNode);
    allNodes.push_back(startNode);

    Node* finalNode = nullptr;

    while (!openList.empty()) {
        // F값이 가장 낮은 노드 찾기
        auto it = std::min_element(openList.begin(), openList.end(), [](Node* a, Node* b) {
            return a->f < b->f;
            });

        Node* current = *it;
        if (current->x == targetCol && current->y == targetRow) {
            finalNode = current;
            break;
        }

        openList.erase(it);
        closedList.push_back(current);

        int dx[] = { 0, 0, 1, -1 };
        int dy[] = { 1, -1, 0, 0 };

        for (int i = 0; i < 4; i++) {
            int nx = current->x + dx[i];
            int ny = current->y + dy[i];

            if (nx < 0 || nx >= ROOM_TILES_W || ny < 0 || ny >= ROOM_TILES_H) continue;
            if (isTileBlocked(nx, ny)) continue; // 실제 충돌 기준 장애물 체크

            // ClosedList 확인
            if (std::any_of(closedList.begin(), closedList.end(), [nx, ny](Node* n) {
                return n->x == nx && n->y == ny;
                })) continue;

            int newG = current->g + 10;

            // OpenList 확인
            auto openIt = std::find_if(openList.begin(), openList.end(), [nx, ny](Node* n) {
                return n->x == nx && n->y == ny;
                });

            if (openIt == openList.end()) {
                Node* newNode = new Node(nx, ny, current);
                newNode->g = newG;
                newNode->h = (std::abs(nx - targetCol) + std::abs(ny - targetRow)) * 10;
                newNode->f = newNode->g + newNode->h;
                openList.push_back(newNode);
                allNodes.push_back(newNode);
            }
            else if (newG < (*openIt)->g) {
                (*openIt)->g = newG;
                (*openIt)->f = (*openIt)->g + (*openIt)->h;
                (*openIt)->parent = current;
            }
        }
    }

    std::vector<Vector2D> path;
    // 부모를 거슬러 올라가므로 경로는 목표에서 시작점 순서로 저장
    if (finalNode) {
        Node* temp = finalNode;
        while (temp) {
            path.push_back(Vector2D(temp->x * TILE_PIXEL + TILE_PIXEL / 2.0f, temp->y * TILE_PIXEL + TILE_PIXEL / 2.0f));
            temp = temp->parent;
        }
    }

    // 경로 좌표를 복사한 뒤 탐색 중 할당한 모든 노드 해제
    for (Node* n : allNodes) {
        if (n != nullptr) {
            delete n;
        }
    }
    allNodes.clear();

    return path;
}

void Map::LoadRewardRoom() {
    for (int y = 0; y < ROOM_TILES_H; y++) {
        for (int x = 0; x < ROOM_TILES_W; x++) {
            mapArray[y][x] = rewardRoomPreset[y][x];
        }
    }
    InitializeDecorations(); // 보상방 파편 갱신
}

void Map::LoadBossRoom() {
    for (int y = 0; y < ROOM_TILES_H; y++) {
        for (int x = 0; x < ROOM_TILES_W; x++) {
            mapArray[y][x] = bossRoomPreset[y][x];
        }
    }
    InitializeDecorations(); // 보스방 파편 갱신
}
