#pragma once

// ==========================================
// [1. 해상도 및 카메라 설정]
// ==========================================
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

// ==========================================
// [2. 맵(방) 설정 — 타일 수 × 타일 픽셀과 반드시 일치]
// ==========================================
constexpr int TILE_PIXEL = 96;
constexpr int ROOM_TILES_W = 20;
constexpr int ROOM_TILES_H = 15;
constexpr int ROOM_WIDTH = ROOM_TILES_W * TILE_PIXEL;
constexpr int ROOM_HEIGHT = ROOM_TILES_H * TILE_PIXEL;

// 총알 스프라이트 좌표(Bullet.cpp) 기준 시트 — 적 탄도 동일 시트를 쓰도록 통일
constexpr const char* BULLET_SPRITE_SHEET = "The Robot.png";

// ==========================================
// [3. 게임 전역 스케일 (스프라이트 배율)]
// ==========================================
constexpr float GLOBAL_SCALE = 2.5f;

// ==========================================
// [4. 밸런스 / AI 기획 수치]
// ==========================================
// 플레이어
constexpr int PLAYER_ROLL_DISTANCE = 180; // 구르기 이동 거리

// 적 (Bullet Kin) AI 거리
constexpr float ENEMY_ATTACK_RANGE = 500.0f;    // 플레이어를 인지하고 사격을 시작하는 최대 거리
constexpr float ENEMY_IDEAL_MAX = 350.0f;       // 적이 머물고 싶어 하는 최적 거리 (최대)
constexpr float ENEMY_IDEAL_MIN = 250.0f;       // 적이 머물고 싶어 하는 최적 거리 (최소)
constexpr float ENEMY_RETREAT_THRESHOLD = 200.0f; // 이 거리보다 가까워지면 필사적으로 뒷걸음질

// ==========================================
// [5. 이동 속도 및 사격 쿨타임 (밸런스)]
// ==========================================
// 플레이어 설정
constexpr float PLAYER_SPEED = 250.0f;      // 플레이어 기본 걷기 속도
constexpr int PLAYER_FIRE_RATE = 150;       // 플레이어 연사 속도 (ms)

// 적 (Bullet Kin) 설정
constexpr float ENEMY_SPEED = 100.0f;       // 적 기본 이동 속도
constexpr int ENEMY_FIRE_RATE = 1000;       // 적 사격 쿨타임 (ms)

// ==========================================
// [6. 물리 효과 (넉백)]
// ==========================================
constexpr float KNOCKBACK_FORCE = 300.0f;
constexpr float KNOCKBACK_FRICTION = 5.0f;
constexpr int HIT_DURATION = 200;       // 넉백으로 밀려나는 시간
constexpr int RECOVERY_DURATION = 200;  // 넉백 후 자세 잡는 시간 (추가됨)

// [7. 지형 타입 정의]
constexpr int TILE_FLOOR = 0;
constexpr int TILE_WALL  = 1;
constexpr int TILE_PIT   = 7; // ★ 구덩이 추가 (구르기로만 통과)

// [8. 잠입용 시야 설정]
constexpr float ENEMY_SIGHT_CHECK_STEP = 20.0f; // 시야 체크 정밀도
