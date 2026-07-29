#include "engine/text.h"

namespace fleshgolem::engine::text {

bool Init() {
    if (!TTF_Init()) {
        SDL_Log("Failed to initialize SDL_ttf: %s", SDL_GetError());
        return false;
    }
    return true;
}

void Quit() { TTF_Quit(); }

TTF_Font* LoadFont(const char* path, float pointSize) {
    TTF_Font* font = TTF_OpenFont(path, pointSize);
    if (font == nullptr) {
        SDL_Log("TTF_OpenFont failed for %s: %s", path, SDL_GetError());
    }
    return font;
}

void CloseFont(TTF_Font* font) {
    if (font != nullptr) {
        TTF_CloseFont(font);
    }
}

void Draw(SDL_Renderer* renderer, TTF_Font* font, float x, float y, SDL_Color color,
          const char* str) {
    if (font == nullptr || str == nullptr || str[0] == '\0') {
        return;
    }

    SDL_Surface* surface = TTF_RenderText_Blended(font, str, 0, color);
    if (surface == nullptr) {
        return;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (texture == nullptr) {
        return;
    }

    const SDL_FRect dst{x, y, static_cast<float>(texture->w), static_cast<float>(texture->h)};
    SDL_RenderTexture(renderer, texture, nullptr, &dst);
    SDL_DestroyTexture(texture);
}

}  // namespace fleshgolem::engine::text
