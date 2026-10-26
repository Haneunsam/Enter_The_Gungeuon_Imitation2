#include "Define.h"
#include "GameObject.h"
#include "Game.h"

GameObject::GameObject(const char* texturesheet, SDL_Renderer* ren, float x, float y, Uint8 r, Uint8 g, Uint8 b) {
    position.x = x;
    position.y = y;
    velocity.x = 0; velocity.y = 0;

    // 받아온 r, g, b를 TextureManager에게 넘겨줍니다.
    objTexture = TextureManager::LoadTexture(texturesheet, ren, r, g, b);

    flip = SDL_FLIP_NONE;
    width = 18; height = 18;
    srcRect = {};
    destRect = { static_cast<int>(x), static_cast<int>(y),
        static_cast<int>(width * GLOBAL_SCALE), static_cast<int>(height * GLOBAL_SCALE) };
}

GameObject::~GameObject() {
    // Shared textures belong to TextureManager and outlive individual objects.
}

void GameObject::Update(float deltaTime) {
    position += velocity * deltaTime;

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;
    // ★ GLOBAL_SCALE (2.5f) 적용
    destRect.w = static_cast<int>(width * GLOBAL_SCALE);
    destRect.h = static_cast<int>(height * GLOBAL_SCALE);
}

void GameObject::Render(SDL_Renderer* ren) {
    SDL_Rect renderRect = destRect;
    // 내가 그려질 위치에서 카메라의 위치만큼 빼줍니다 (오프셋)
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    // destRect가 아니라 renderRect를 그립니다!
    TextureManager::Draw(objTexture, srcRect, renderRect, ren, flip);
}
