#include "Define.h"
#include "GameObject.h"
#include "Game.h"

GameObject::GameObject(const char* texturesheet, SDL_Renderer* ren, float x, float y, Uint8 r, Uint8 g, Uint8 b) {
    position.x = x;
    position.y = y;
    velocity.x = 0; velocity.y = 0;

    objTexture = TextureManager::LoadTexture(texturesheet, ren, r, g, b);

    flip = SDL_FLIP_NONE;
    width = 18; height = 18;
    srcRect = {};
    destRect = { static_cast<int>(x), static_cast<int>(y),
        static_cast<int>(width * GLOBAL_SCALE), static_cast<int>(height * GLOBAL_SCALE) };
}

GameObject::~GameObject() {
    // 공유 텍스처는 TextureManager가 소유하므로 객체 소멸 시 해제하지 않음.
}

void GameObject::Update(float deltaTime) {
    position += velocity * deltaTime;

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;
    destRect.w = static_cast<int>(width * GLOBAL_SCALE);
    destRect.h = static_cast<int>(height * GLOBAL_SCALE);
}

void GameObject::Render(SDL_Renderer* ren) {
    SDL_Rect renderRect = destRect;
    // 월드 좌표의 destRect를 유지하고 그릴 때만 화면 좌표로 변환
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    TextureManager::Draw(objTexture, srcRect, renderRect, ren, flip);
}
