#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <string>

namespace fleshgolem::engine {
SDL_Texture* LoadTextureFromPng(SDL_Renderer* renderer, const std::string& path);

}
