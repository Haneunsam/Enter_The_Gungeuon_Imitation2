#include "TextureManager.h"
#include <iostream>

SDL_Texture* TextureManager::LoadTexture(const char* fileName, SDL_Renderer* ren, Uint8 r, Uint8 g, Uint8 b) {
    SDL_Surface* tempSurface = IMG_Load(fileName);
    if (!tempSurface) return nullptr;

    // 이제 하드코딩된 하늘색 대신, 넘겨받은 r, g, b 값을 사용해 투명색을 지정합니다!
    Uint32 colorkey = SDL_MapRGB(tempSurface->format, r, g, b);
    SDL_SetColorKey(tempSurface, SDL_TRUE, colorkey);

    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, tempSurface);
    SDL_FreeSurface(tempSurface);
    return tex;
}

// Draw 함수는 기존과 동일하게 둡니다.
void TextureManager::Draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* ren, SDL_RendererFlip flip) {
    SDL_RenderCopyEx(ren, tex, &src, &dest, 0.0, NULL, flip);
}