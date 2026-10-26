#pragma once

// 해상도 및 카메라 설정
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

// 맵(방) 설정 — 타일 수 × 타일 픽셀과 반드시 일치
constexpr int TILE_PIXEL = 96;
constexpr int ROOM_TILES_W = 20;
constexpr int ROOM_TILES_H = 15;
constexpr int ROOM_WIDTH = ROOM_TILES_W * TILE_PIXEL;
constexpr int ROOM_HEIGHT = ROOM_TILES_H * TILE_PIXEL;

// 기본 탄환 스프라이트 시트 경로 (현재 생성 코드는 WeaponProfile 또는 전달된 경로 사용)
constexpr const char* BULLET_SPRITE_SHEET = "The Robot.png";

// 게임 전역 스케일 (스프라이트 배율)
constexpr float GLOBAL_SCALE = 2.5f;

// 밸런스 / AI 기획 수치
// 플레이어
constexpr int PLAYER_ROLL_DISTANCE = 180; // 구르기 거리용 상수 (현재 Player는 자체 rollDistance 사용)

// 적 (Bullet Kin) AI 거리
constexpr float ENEMY_ATTACK_RANGE = 500.0f;    // 플레이어를 인지하고 사격을 시작하는 최대 거리
constexpr float ENEMY_IDEAL_MAX = 350.0f;       // 적이 머물고 싶어 하는 최적 거리 (최대)
constexpr float ENEMY_IDEAL_MIN = 250.0f;       // 적이 머물고 싶어 하는 최적 거리 (최소)
constexpr float ENEMY_RETREAT_THRESHOLD = 200.0f; // 후퇴 거리용 상수 (현재 AI에서는 미사용)

// 이동 속도 및 사격 쿨타임 (밸런스)
// 플레이어 설정
constexpr float PLAYER_SPEED = 250.0f;      // 플레이어 기본 걷기 속도
constexpr int PLAYER_FIRE_RATE = 150;       // 발사 간격용 상수 (현재 무기별 WeaponProfile 사용)

// 적 (Bullet Kin) 설정
constexpr float ENEMY_SPEED = 100.0f;       // 적 기본 이동 속도
constexpr int ENEMY_FIRE_RATE = 1000;       // 적 사격 쿨타임 (ms)

// 물리 효과 (넉백)
constexpr float KNOCKBACK_FORCE = 300.0f;
constexpr float KNOCKBACK_FRICTION = 5.0f;
constexpr int HIT_DURATION = 200;       // 넉백 지속 시간(ms)
constexpr int RECOVERY_DURATION = 200;  // 넉백 후 회복 시간(ms)

// 지형 타입 정의
constexpr int TILE_FLOOR = 0;
constexpr int TILE_WALL  = 1;
constexpr int TILE_PIT   = 7; // 구덩이 (통과 허용 상태에서는 물리 충돌 생략)

// 잠입용 시야 설정
constexpr float ENEMY_SIGHT_CHECK_STEP = 20.0f; // 시야 샘플 간격용 상수 (Map.cpp의 동명 매크로와 별개)
