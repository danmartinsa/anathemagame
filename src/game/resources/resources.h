#pragma once

#include <SDL3/SDL.h>

#include <vector>

namespace fleshgolem::game {

class Resources {
   public:
    Resources() = default;
    Resources(const Resources&) = default;
    Resources(Resources&&) = delete;
    Resources& operator=(const Resources&) = default;
    Resources& operator=(Resources&&) = delete;
    ~Resources();

    std::vector<SDL_Texture*> textures;

    void DestroyAssets();

    [[nodiscard]] SDL_Texture* LoadTexture(SDL_Renderer* renderer, const char* path) const;

    void LoadAssets(SDL_Renderer* renderer);
};

}  // namespace fleshgolem::game
