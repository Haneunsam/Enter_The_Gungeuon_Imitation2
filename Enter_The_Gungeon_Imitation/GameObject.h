#pragma once
#include "TextureManager.h"
#include "Vector2D.h"
#include <SDL.h>
#include <vector>

class GameObject {
public:
    Vector2D position;
    Vector2D velocity;
    int width, height;

    GameObject(const char* texturesheet, SDL_Renderer* ren, float x, float y, Uint8 r = 98, Uint8 g = 120, Uint8 b = 183);
    virtual ~GameObject();

    virtual void Update(float deltaTime);
    virtual void Render(SDL_Renderer* ren);
    SDL_Rect GetDestRect() const { return destRect; }

protected:
    SDL_Texture* objTexture;
    SDL_Rect srcRect, destRect;
    SDL_RendererFlip flip;

    // ★ Player와 Enemy에서 겹치는 공통 변수들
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