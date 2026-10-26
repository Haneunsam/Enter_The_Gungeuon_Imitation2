#pragma once
#include <SDL.h>
#include <SDL_image.h>

class TextureManager {
public:
    // 렌더러·파일명·투명색별 캐시에서 빌린 텍스처 반환. 호출자는 해제하지 않음.
    static SDL_Texture* LoadTexture(const char* fileName, SDL_Renderer* ren, Uint8 r, Uint8 g, Uint8 b);
    // 게임 객체를 모두 제거한 뒤, 렌더러를 파괴하기 전에 호출.
    static void Clear(SDL_Renderer* ren);
    static void Draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* ren, SDL_RendererFlip flip = SDL_FLIP_NONE);
};
