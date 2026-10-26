#pragma once
#include <SDL.h>
#include <SDL_image.h>

class TextureManager {
public:
    // Borrowed texture, cached by renderer, file name and transparency key.
    static SDL_Texture* LoadTexture(const char* fileName, SDL_Renderer* ren, Uint8 r, Uint8 g, Uint8 b);
    // Call after destroying game objects and before destroying their renderer.
    static void Clear(SDL_Renderer* ren);
    static void Draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* ren, SDL_RendererFlip flip = SDL_FLIP_NONE);
};
