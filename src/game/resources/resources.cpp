#include "game/resources/resources.h"

#include <SDL3/SDL_surface.h>

#include "engine/texture.h"

namespace fleshgolem::game {

Resources::~Resources() { DestroyAssets(); }

void Resources::DestroyAssets() {
    for (SDL_Texture* texture : textures) {
        SDL_DestroyTexture(texture);
    }

    textures.clear();
}

SDL_Texture* Resources::LoadTexture(SDL_Renderer* renderer, const char* path) const {
    return engine::LoadTextureFromPng(renderer, path);
}

void Resources::LoadAssets(SDL_Renderer* renderer) {
    DestroyAssets();

    (void)renderer;
}

}  // namespace fleshgolem::game
