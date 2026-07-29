#include "game/resources/resources.h"

#include <SDL3/SDL_surface.h>

namespace fleshgolem::game {

Resources::~Resources() { DestroyAssets(); }

void Resources::DestroyAssets() {
    for (SDL_Texture* texture : textures) {
        SDL_DestroyTexture(texture);
    }

    textures.clear();
}

SDL_Texture* Resources::LoadTexture(SDL_Renderer* renderer, const char* path) const {
    if (renderer == nullptr) {
        SDL_Log("LoadTexture failed for %s: renderer is null", path);
        return nullptr;
    }

    SDL_Surface* surface = SDL_LoadPNG(path);
    if (surface == nullptr) {
        SDL_Log("SDL_LoadPNG failed for %s: %s", path, SDL_GetError());
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (texture == nullptr) {
        SDL_Log("SDL_CreateTextureFromSurface failed for %s: %s", path, SDL_GetError());
        return nullptr;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    return texture;
}

void Resources::LoadAssets(SDL_Renderer* renderer) {
    DestroyAssets();

    (void)renderer;
}

}  // namespace fleshgolem::game
