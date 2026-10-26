#include "TextureManager.h"
#include <iostream>
#include <map>
#include <string>
#include <tuple>

namespace {
    using TextureKey = std::tuple<std::string, Uint8, Uint8, Uint8>;
    std::map<SDL_Renderer*, std::map<TextureKey, SDL_Texture*>> textures;
}

SDL_Texture* TextureManager::LoadTexture(const char* fileName, SDL_Renderer* ren, Uint8 r, Uint8 g, Uint8 b) {
    if (!fileName || !ren) return nullptr;
    auto& cache = textures[ren];
    const TextureKey key{ fileName, r, g, b };
    const auto existing = cache.find(key);
    if (existing != cache.end()) return existing->second;

    SDL_Surface* tempSurface = IMG_Load(fileName);
    if (!tempSurface) {
        std::cerr << "Texture load failed (" << fileName << "): " << IMG_GetError() << '\n';
        return nullptr;
    }

    // 이제 하드코딩된 하늘색 대신, 넘겨받은 r, g, b 값을 사용해 투명색을 지정합니다!
    Uint32 colorkey = SDL_MapRGB(tempSurface->format, r, g, b);
    SDL_SetColorKey(tempSurface, SDL_TRUE, colorkey);

    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, tempSurface);
    SDL_FreeSurface(tempSurface);
    if (tex) cache.emplace(key, tex);
    return tex;
}

void TextureManager::Clear(SDL_Renderer* ren) {
    const auto it = textures.find(ren);
    if (it == textures.end()) return;
    for (const auto& entry : it->second) SDL_DestroyTexture(entry.second);
    textures.erase(it);
}

// Draw 함수는 기존과 동일하게 둡니다.
void TextureManager::Draw(SDL_Texture* tex, SDL_Rect src, SDL_Rect dest, SDL_Renderer* ren, SDL_RendererFlip flip) {
    SDL_RenderCopyEx(ren, tex, &src, &dest, 0.0, NULL, flip);
}
