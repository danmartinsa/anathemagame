#include "engine/texture.h"

#include <SDL3/SDL_surface.h>
#include <string>

namespace fleshgolem::engine {

    SDL_Texture* LoadTextureFromPng(SDL_Renderer* renderer, const std::string& path) {
    if (renderer == nullptr) {
        SDL_Log("LoadTexture failed for %s: renderer is null", path.c_str());
        return nullptr;
    }

    SDL_Surface* surface = SDL_LoadPNG(path.c_str());
    if (surface == nullptr) {
        SDL_Log("SDL_LoadPNG failed for %s: %s", path.c_str(), SDL_GetError());
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (texture == nullptr) {
        SDL_Log("SDL_CreateTextureFromSurface failed for %s: %s", path.c_str(), SDL_GetError());
        return nullptr;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    return texture;
}
}  // namespace fleshgolem::engine
