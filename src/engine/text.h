#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace fleshgolem::engine::text {

[[nodiscard]] bool Init();
void Quit();

[[nodiscard]] TTF_Font* LoadFont(const char* path, float pointSize);
void CloseFont(TTF_Font* font);

// ponytail: rebuilds a texture every call, no glyph/string cache. Fine at our
// current text volume (a handful of HUD labels/frame); add a cache keyed on
// (font, size, string) if a profile ever shows this line hot.
void Draw(SDL_Renderer* renderer, TTF_Font* font, float x, float y, SDL_Color color,
          const char* str);

}  // namespace fleshgolem::engine::text
