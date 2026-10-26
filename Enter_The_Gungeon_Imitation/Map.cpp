#include "Map.h"
#include "Define.h"
#include "Game.h"
#include "MapConfig.h"
#include <iostream>
#include <cmath>
#include <algorithm>

// Define.h에 정의되어 있지 않다면 여기서 사용합니다.
#ifndef ENEMY_SIGHT_CHECK_STEP
#define ENEMY_SIGHT_CHECK_STEP 16.0f 
#endif

namespace {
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

// --- [방 로드 시 파편 데이터를 초기화하는 헬퍼 함수] ---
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
            // 시야 차단은 "벽"만 대상으로 하되, 타일 전체가 아닌 실제 충돌 박스 기준으로 판정합니다.
            if ((type >= 1 && type <= 6) || type == 8) {
                SDL_Rect wallRects[2];
                int nWalls = 0;
                if (type == 8) {
                    // 중앙 장애물(8번)은 시야 차단을 좀 더 크게 잡아
                    // 벽에 붙은 플레이어를 직접 보려고 벽에 비비는 현상을 줄입니다.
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
        // 5번 모서리의 무적 지대 제거:
        // 타일 전체가 아니라 "상단 + 측면"만 총알 차단으로 처리합니다.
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
        // 외곽 상단 벽: 여전히 타일 전체를 막아 탈출 방지
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 8:
        // 중앙 장애물 벽: 큰 블럭처럼 타일 전체를 막습니다.
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 7: // 구덩이
        rects[count++] = { wx, wy, TILE_PIXEL, TILE_PIXEL };
        break;

    case 3: // 오른쪽 사이드 벽 (정상 수치 16px)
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

    // 8번의 반복으로 충돌을 정밀하게 분리
    for (int iter = 0; iter < 8; ++iter) {
        SDL_Rect p = { static_cast<int>(posX), static_cast<int>(posY), iw, ih };
        bool separated = false;
        // Include a one-tile margin for wall rectangles extending past their tile.
        // Recompute after each separation because the entity may enter a new tile.
        const int firstCol = std::max(0, static_cast<int>(std::floor(posX / TILE_PIXEL)) - 1);
        const int lastCol = std::min(ROOM_TILES_W - 1, static_cast<int>(std::floor((posX + iw) / TILE_PIXEL)) + 1);
        const int firstRow = std::max(0, static_cast<int>(std::floor(posY / TILE_PIXEL)) - 1);
        const int lastRow = std::min(ROOM_TILES_H - 1, static_cast<int>(std::floor((posY + ih) / TILE_PIXEL)) + 1);

        for (int row = firstRow; row <= lastRow && !separated; ++row) {
            for (int col = firstCol; col <= lastCol && !separated; ++col) {

                int tileType = mapArray[row][col]; // ★ 변수 선언

                // ★ 핵심: 구덩이(7)타일인데 구르는 중(isRolling)이면 물리 충돌을 무시하고 지나감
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

    // --- [설정 값] ---
    constexpr Uint8 kShadowAlpha = 110;
    const int sOffset = (int)(6 * GLOBAL_SCALE); // 입체감 오프셋 (오른쪽 위 방향)

    // --- [PASS 1] 모든 바닥 및 파편 그리기 ---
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

    // --- [PASS 2] 통합 그림자 그리기 (사각형 방식) ---
    // 겹치는 부분의 색이 진해지지 않도록 그림자만 먼저 싹 깔아줍니다.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, kShadowAlpha);

    for (int row = 0; row < ROOM_TILES_H; row++) {
        for (int col = 0; col < ROOM_TILES_W; col++) {
            int type = mapArray[row][col];
            // 상단 벽(1), 모서리(5,6), 중앙기둥(8)만 입체감 적용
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

    // --- [PASS 3] 모든 벽 본체 및 구덩이 그리기 ---
    // 아래쪽 벽이 위쪽 벽을 덮도록 Y축 역순으로 그리면 겹침이 더 자연스럽습니다.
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

    // 1. 예외 처리
    if (startCol == targetCol && startRow == targetRow) return {};

    const auto isTileBlocked = [this](int col, int row) -> bool {
        if (col < 0 || col >= ROOM_TILES_W || row < 0 || row >= ROOM_TILES_H) return true;
        const float centerX = col * TILE_PIXEL + TILE_PIXEL * 0.5f;
        const float centerY = row * TILE_PIXEL + TILE_PIXEL * 0.5f;
        const float probe = 10.0f;
        return IsWallAt(centerX, centerY) ||
            IsWallAt(centerX + probe, centerY) ||
            IsWallAt(centerX - probe, centerY) ||
            IsWallAt(centerX, centerY + probe) ||
            IsWallAt(centerX, centerY - probe);
        };

    // 플레이어가 벽 안으로 들어간 경우에도 추적을 유지하기 위해
    // 목표 타일이 막혀 있으면 가장 가까운 이동 가능 타일로 보정합니다.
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

            //int penalty = 0;
            //// 주변 8칸 페널티 검사 (주변에 벽이 있으면 비용 증가)
            //for (int sy = -1; sy <= 1; sy++) {
            //    for (int sx = -1; sx <= 1; sx++) {
            //        int tx = nx + sx; int ty = ny + sy;
            //        if (tx >= 0 && tx < ROOM_TILES_W && ty >= 0 && ty < ROOM_TILES_H) {
            //            if (isTileBlocked(tx, ty)) { penalty = 60; break; }
            //        }
            //    }
            //    if (penalty > 0) break;
            //}

            //int newG = current->g + 10 + penalty;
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
    if (finalNode) {
        Node* temp = finalNode;
        while (temp) {
            path.push_back(Vector2D(temp->x * TILE_PIXEL + TILE_PIXEL / 2.0f, temp->y * TILE_PIXEL + TILE_PIXEL / 2.0f));
            temp = temp->parent;
        }
    }

    // ★ 메모리 해제 순서 및 안전성 확보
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
