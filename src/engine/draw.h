#pragma once

#include <SDL3/SDL.h>

namespace fleshgolem::engine {

struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a = 255;
};

void SetDrawColor(SDL_Renderer* renderer, Color color);
void FillRect(SDL_Renderer* renderer, float x, float y, float w, float h, Color color);
void StrokeRect(SDL_Renderer* renderer, float x, float y, float w, float h, Color color);
void DrawLine(SDL_Renderer* renderer, float x1, float y1, float x2, float y2, Color color);

}  // namespace fleshgolem::engine
