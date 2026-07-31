#pragma once

#include "engine/draw.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fleshgolem::engine {

// Named lookup into a sprite sheet texture. No file/JSON loading yet — there
// is no art to load. MakePlaceholder builds a tiny procedural sheet (one flat
// color per name) so the atlas API can be used and demoed now; swap in a
// PNG+manifest loader here once real art exists (target shape: LoadTexture
// for the sheet, a name->SDL_FRect map parsed from a manifest file).
class Atlas {
   public:
    Atlas() = default;
    ~Atlas();
    Atlas(const Atlas&) = delete;
    Atlas& operator=(const Atlas&) = delete;
    Atlas(Atlas&& other) noexcept;
    Atlas& operator=(Atlas&& other) noexcept;

    static Atlas MakePlaceholder(SDL_Renderer* renderer,
                                  const std::vector<std::pair<std::string, Color>>& tiles,
                                  int tileSize);

    static Atlas Load(SDL_Renderer* renderer, const std::string& pngPath, const std::string& manifestPath);

    [[nodiscard]] const SDL_FRect* Find(std::string_view name) const;
    [[nodiscard]] SDL_Texture* texture() const { return texture_; }

   private:
    SDL_Texture* texture_ = nullptr;
    std::unordered_map<std::string, SDL_FRect> sprites_;
};

void DrawSprite(SDL_Renderer* renderer, const Atlas& atlas, std::string_view name, SDL_FRect dst);

}  // namespace fleshgolem::engine
