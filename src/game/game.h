#pragma once

#include "engine/application.h"
#include "game/resources/resources.h"

#include <SDL3/SDL.h>

namespace fleshgolem::game {

class Game final : public engine::GameInterface {
   public:
    Game();

    [[nodiscard]] const engine::ApplicationConfig& Config() const override;
    bool Initialize(SDL_Renderer* renderer) override;
    void Shutdown() override;
    void HandleEvent(const SDL_Event& event) override;
    void Update(float deltaTime) override;
    void Render(SDL_Renderer* renderer) const override;

   private:
    engine::ApplicationConfig config_;
    Resources resources_;
};

}  // namespace fleshgolem::game
