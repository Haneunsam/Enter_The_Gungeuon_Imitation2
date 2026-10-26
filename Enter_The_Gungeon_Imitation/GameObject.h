#pragma once
#include "Define.h"
#include "TextureManager.h"
#include "Vector2D.h"
#include <SDL.h>
#include <vector>

class GameObject {
public:
    // position은 좌상단 월드 좌표, velocity는 초당 월드 이동량
    Vector2D position;
    Vector2D velocity;
    // 배율 적용 전 크기. 기본 충돌·렌더링 크기는 GLOBAL_SCALE 적용.
    int width, height;

    GameObject(const char* texturesheet, SDL_Renderer* ren, float x, float y, Uint8 r = 98, Uint8 g = 120, Uint8 b = 183);
    virtual ~GameObject();

    virtual void Update(float deltaTime);
    virtual void Render(SDL_Renderer* ren);
    SDL_Rect GetDestRect() const { return destRect; }

    // 스프라이트 크기와 전역 배율을 반영한 월드 중심 좌표
    virtual Vector2D GetWorldCenter() const {
        return Vector2D(position.x + (width * GLOBAL_SCALE) / 2.0f, position.y + (height * GLOBAL_SCALE) / 2.0f);
    }

protected:
    // TextureManager가 소유한 공유 텍스처를 빌려 사용
    SDL_Texture* objTexture;
    // srcRect는 시트의 픽셀 영역, destRect는 배율을 적용한 월드 영역
    SDL_Rect srcRect, destRect;
    SDL_RendererFlip flip;

    float speed;
    bool isMoving;

    enum class Facing { UP, DOWN, SIDE };
    Facing currentFacing;

    std::vector<SDL_Rect>* currentAnim;
    int currentFrame;
    Uint32 frameTimer;

    std::vector<SDL_Rect> idleDownFrames, walkDownFrames;
    std::vector<SDL_Rect> idleUpFrames, walkUpFrames;
    std::vector<SDL_Rect> idleSideFrames, walkSideFrames;
};