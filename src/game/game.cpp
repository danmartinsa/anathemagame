#include "game/game.h"

#include <SDL3/SDL_render.h>

namespace fleshgolem::game {

Game::Game() : config_{1280, 720, 0.05f, "Fleshgolem: Anathema"} {}

const engine::ApplicationConfig& Game::Config() const { return config_; }

bool Game::Initialize(SDL_Renderer* renderer) {
    resources_.LoadAssets(renderer);
    return true;
}

void Game::Shutdown() { resources_.DestroyAssets(); }

void Game::HandleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_ESCAPE) {
                SDL_Event quit{SDL_EVENT_QUIT};
                SDL_PushEvent(&quit);
            }
            break;
        default:
            break;
    }
}

void Game::Update(float deltaTime) { (void)deltaTime; }

void Game::Render(SDL_Renderer* renderer) const {
    SDL_SetRenderDrawColor(renderer, 10, 10, 15, 255);
    SDL_RenderClear(renderer);
}

}  // namespace fleshgolem::game
