#include "engine/draw.h"

namespace fleshgolem::engine {

void SetDrawColor(SDL_Renderer* renderer, Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void FillRect(SDL_Renderer* renderer, float x, float y, float w, float h, Color color) {
    const SDL_FRect rect{x, y, w, h};
    SetDrawColor(renderer, color);
    SDL_RenderFillRect(renderer, &rect);
}

void StrokeRect(SDL_Renderer* renderer, float x, float y, float w, float h, Color color) {
    const SDL_FRect rect{x, y, w, h};
    SetDrawColor(renderer, color);
    SDL_RenderRect(renderer, &rect);
}

void DrawLine(SDL_Renderer* renderer, float x1, float y1, float x2, float y2, Color color) {
    SetDrawColor(renderer, color);
    SDL_RenderLine(renderer, x1, y1, x2, y2);
}

}  // namespace fleshgolem::engine
