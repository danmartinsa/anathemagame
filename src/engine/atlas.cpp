#include "engine/atlas.h"

#include <SDL3/SDL_surface.h>

#include <fstream>
#include <nlohmann/json.hpp>

#include "engine/texture.h"

namespace fleshgolem::engine {

Atlas::~Atlas() {
    if (texture_ != nullptr) {
        SDL_DestroyTexture(texture_);
    }
}

Atlas::Atlas(Atlas&& other) noexcept
    : texture_(other.texture_), sprites_(std::move(other.sprites_)) {
    other.texture_ = nullptr;
}

Atlas& Atlas::operator=(Atlas&& other) noexcept {
    if (this != &other) {
        if (texture_ != nullptr) {
            SDL_DestroyTexture(texture_);
        }
        texture_ = other.texture_;
        sprites_ = std::move(other.sprites_);
        other.texture_ = nullptr;
    }
    return *this;
}

Atlas Atlas::MakePlaceholder(SDL_Renderer* renderer,
                             const std::vector<std::pair<std::string, Color>>& tiles,
                             int tileSize) {
    Atlas atlas;
    if (tiles.empty()) {
        return atlas;
    }

    const int sheetWidth = tileSize * static_cast<int>(tiles.size());
    SDL_Surface* surface = SDL_CreateSurface(sheetWidth, tileSize, SDL_PIXELFORMAT_RGBA32);
    if (surface == nullptr) {
        SDL_Log("Atlas::MakePlaceholder: SDL_CreateSurface failed: %s", SDL_GetError());
        return atlas;
    }

    for (size_t i = 0; i < tiles.size(); ++i) {
        const auto& [name, color] = tiles[i];
        const SDL_Rect cell{static_cast<int>(i) * tileSize, 0, tileSize, tileSize};
        const Uint32 mapped = SDL_MapSurfaceRGBA(surface, color.r, color.g, color.b, color.a);
        SDL_FillSurfaceRect(surface, &cell, mapped);
        atlas.sprites_[name] =
            SDL_FRect{static_cast<float>(cell.x), 0.0f, static_cast<float>(tileSize),
                      static_cast<float>(tileSize)};
    }

    atlas.texture_ = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (atlas.texture_ != nullptr) {
        SDL_SetTextureScaleMode(atlas.texture_, SDL_SCALEMODE_NEAREST);
    }

    return atlas;
}

Atlas Atlas::Load(SDL_Renderer* renderer, const std::string& pngPath,
                  const std::string& manifestPath) {
    Atlas atlas;

    std::ifstream file(manifestPath);
    if (!file) {
        SDL_Log("Atlas::Load cannot opne manifest %s", manifestPath.c_str());
        return atlas;
    }

    nlohmann::json manifest;
    file >> manifest;

    for (const auto& [name, rect] : manifest.items()) {
        atlas.sprites_[name] = SDL_FRect{rect.at("x").get<float>(), rect.at("y").get<float>(),
                                         rect.at("w").get<float>(), rect.at("h").get<float>()};
    }

    atlas.texture_ = LoadTextureFromPng(renderer, pngPath);

    return atlas;
}

const SDL_FRect* Atlas::Find(std::string_view name) const {
    const auto it = sprites_.find(std::string(name));
    return it == sprites_.end() ? nullptr : &it->second;
}

void DrawSprite(SDL_Renderer* renderer, const Atlas& atlas, std::string_view name, SDL_FRect dst) {
    const SDL_FRect* src = atlas.Find(name);
    if (src == nullptr || atlas.texture() == nullptr) {
        return;
    }
    SDL_RenderTexture(renderer, atlas.texture(), src, &dst);
}

}  // namespace fleshgolem::engine
