#pragma once
#include <SDL.h>
#include <SDL_image.h>

class TextureManager {
public:
    // r, g, b 매개변수를 추가합니다.
    static SDL_Texture* LoadTexture(const char* fileName, SDL_Renderer* ren, Uint8 r, Uint8 g, Uint8 b);
    static void Draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* ren, SDL_RendererFlip flip = SDL_FLIP_NONE);
};