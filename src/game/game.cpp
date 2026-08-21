#include "game/game.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <glm/glm.hpp>
#include <glm/vec2.hpp>

#include "engine/draw.h"
#include "engine/text.h"

namespace fleshgolem::game {

namespace {

constexpr int kMapW = 10, kMapH = 8;
constexpr const char* kFixtureMap[kMapH] = {
    "##########", "#........#", "#..####..#", "#..#..#..#",
    "#........#", "#..####..#", "#........#", "##########",
};

bool BlocksMove(glm::ivec2 tile) {
    if (tile.x < 0 || tile.y < 0 || tile.x >= kMapW || tile.y >= kMapH) return true;
    return kFixtureMap[tile.y][tile.x] == '#';
}

constexpr float kTileWorldSize = 16.0f;
constexpr float kMoveSeconds = 0.12f;
constexpr float kMoveRepeatDelay = 0.08f;

constexpr glm::ivec2 kMoveDirections[8] = {
    {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1},
};

}  // namespace

Game::Game()
    : config_{1280, 720, 0.05f, "Fleshgolem: Anathema"},
      camera_(static_cast<float>(config_.windowWidth), static_cast<float>(config_.windowHeight)) {}

const engine::ApplicationConfig& Game::Config() const { return config_; }

bool Game::Initialize(SDL_Renderer* renderer) {
    resources_.LoadAssets(renderer);

    if (!engine::text::Init()) {
        return false;
    }

    font_ = engine::text::LoadFont("assets/fonts/LiberationSans-Regular.ttf", 16.0f);
    if (font_ == nullptr) {
        return false;
    }

    // Stage 0 demo tiles. Swap for real art via a file-based Atlas loader
    // once a sprite sheet exists.
    atlas_ = engine::Atlas::MakePlaceholder(renderer,
                                            {
                                                {"tile_a", engine::Color{54, 48, 42, 255}},
                                                {"tile_b", engine::Color{70, 62, 52, 255}},
                                            },
                                            32);

    playerAtlas0_ = engine::Atlas::Load(renderer, "assets/sprites/dawnlike/Characters/Player0.png",
                                        "assets/sprites/dawnlike/Characters/Player0.json");
    playerAtlas1_ = engine::Atlas::Load(renderer, "assets/sprites/dawnlike/Characters/Player1.png",
                                        "assets/sprites/dawnlike/Characters/Player1.json");
    floorAtlas_ = engine::Atlas::Load(renderer, "assets/sprites/dawnlike/Objects/Floor.png",
                                      "assets/sprites/dawnlike/Objects/Floor.json");
    wallAtlas_ = engine::Atlas::Load(renderer, "assets/sprites/dawnlike/Objects/Wall.png",
                                     "assets/sprites/dawnlike/Objects/Wall.json");
    const entt::entity player = registry_.create();
    registry_.emplace<PlayerTag>(player);
    registry_.emplace<GridPos>(player, glm::ivec2{2, 2});
    registry_.emplace<RenderPos>(player, glm::vec2{2 * 16.0f, 2 * 16.0f});
    registry_.emplace<AnimatedSprite>(player,
                                      engine::FrameAnimation{{"Player0_0_0", "Player1_0_0"}, 0.06f},
                                      engine::FrameAnimation{{"Player0_0_0"}, 1.0f});

    return true;
}

void Game::Shutdown() {
    engine::text::CloseFont(font_);
    font_ = nullptr;
    engine::text::Quit();
    resources_.DestroyAssets();
}

void Game::HandleEvent(const SDL_Event& event) {
    input_.HandleEvent(event);

    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
        SDL_Event quit{SDL_EVENT_QUIT};
        SDL_PushEvent(&quit);
    }
}

void Game::Update(float deltaTime) {
    for (size_t i = 0; i < static_cast<size_t>(engine::Action::Count); ++i) {
        const auto action = static_cast<engine::Action>(i);
        if (input_.Pressed(action)) {
            SDL_Log("action: %s", engine::ToString(action));
        }
    }

    if (input_.MouseHeld(SDL_BUTTON_MIDDLE)) {
        camera_.Pan(-input_.MouseDelta() / camera_.zoom());
    }
    if (input_.WheelDelta() > 0.0f) {
        camera_.ZoomIn();
    } else if (input_.WheelDelta() < 0.0f) {
        camera_.ZoomOut();
    }

    for (const auto entity : registry_.view<PlayerTag, GridPos, RenderPos, AnimatedSprite>()) {
        if (registry_.all_of<MoveTween>(entity)) {
            auto& tween = registry_.get<MoveTween>(entity);
            tween.t += deltaTime / kMoveSeconds;

            auto& renderPos = registry_.get<RenderPos>(entity);
            renderPos.world = glm::mix(tween.from, tween.to, std::min(tween.t, 1.0f));

            if (tween.t >= 1.0f) {
                renderPos.world = tween.to;
                registry_.remove<MoveTween>(entity);
                registry_.get<AnimatedSprite>(entity).moving = false;
                registry_.emplace<MoveCooldown>(entity, MoveCooldown{kMoveRepeatDelay});
            }
        } else if (registry_.all_of<MoveCooldown>(entity)) {
            auto& cooldown = registry_.get<MoveCooldown>(entity);
            cooldown.remaining -= deltaTime;
            if (cooldown.remaining <= 0.0f) {
                registry_.remove<MoveCooldown>(entity);
            }
        } else {
            glm::ivec2 direction{0, 0};
            for (size_t i = 0; i < 8; ++i) {
                if (input_.Held(static_cast<engine::Action>(i))) {
                    direction = kMoveDirections[i];
                    break;
                }
            }
            if (direction != glm::ivec2{0, 0}) {
                auto& gridPos = registry_.get<GridPos>(entity);
                const glm::ivec2 target = gridPos.tile + direction;
                if (!BlocksMove(target)) {
                    gridPos.tile = target;
                    auto& renderPos = registry_.get<RenderPos>(entity);
                    registry_.emplace<MoveTween>(
                        entity,
                        MoveTween{renderPos.world, glm::vec2(target) * kTileWorldSize, 0.0f});
                    registry_.get<AnimatedSprite>(entity).moving = true;
                }
            }
        }
        auto& sprite = registry_.get<AnimatedSprite>(entity);
        if (sprite.moving) {
            sprite.walk.Advance(deltaTime);
            sprite.idle.Reset();
        } else {
            sprite.idle.Advance(deltaTime);
            sprite.walk.Reset();
        }

        auto& renderPos = registry_.get<RenderPos>(entity);
        camera_.CenterOn(renderPos.world);
    }

    input_.EndFrame();
}

void Game::Render(SDL_Renderer* renderer) const {
    SDL_SetRenderDrawColor(renderer, 10, 10, 15, 255);
    SDL_RenderClear(renderer);

    for (int row = 0; row < kMapH; ++row) {
        for (int col = 0; col < kMapW; ++col) {
            const glm::vec2 world{static_cast<float>(col) * kTileWorldSize,
                                  static_cast<float>(row) * kTileWorldSize};
            const glm::vec2 screen = camera_.WorldToScreen(world);
            const float size = kTileWorldSize * camera_.zoom();
            const bool wall = kFixtureMap[row][col] == '#';
            const char* name = wall ? "Wall_2_0" : "Floor_2_0";
            const engine::Atlas& tileAtlas = wall ? wallAtlas_ : floorAtlas_;
            engine::DrawSprite(renderer, tileAtlas, name,
                               SDL_FRect{screen.x, screen.y, size, size});
        }
    }

    for (const auto entity : registry_.view<PlayerTag, RenderPos, AnimatedSprite>()) {
        const auto& renderPos = registry_.get<RenderPos>(entity);
        const auto& sprite = registry_.get<AnimatedSprite>(entity);
        const std::string& frame = sprite.moving ? sprite.walk.Current() : sprite.idle.Current();
        const engine::Atlas& playerAtlas =
            frame.starts_with("Player0_") ? playerAtlas0_ : playerAtlas1_;

        const glm::vec2 screen = camera_.WorldToScreen(renderPos.world);
        const float size = kTileWorldSize * camera_.zoom();
        engine::DrawSprite(renderer, playerAtlas, frame, SDL_FRect{screen.x, screen.y, size, size});
    }
    engine::text::Draw(renderer, font_, 16.0f, 16.0f, SDL_Color{220, 214, 200, 255},
                       "FLESHGOLEM: ANATHEMA -- STAGE 0 ENGINE DEMO");

    char status[128];
    const glm::vec2 mouse = input_.MousePosition();
    std::snprintf(status, sizeof(status),
                  "zoom x%.0f  mouse (%.0f, %.0f)  middle-drag pan, wheel zoom",
                  static_cast<double>(camera_.zoom()), static_cast<double>(mouse.x),
                  static_cast<double>(mouse.y));
    engine::text::Draw(renderer, font_, 16.0f, 40.0f, SDL_Color{150, 150, 160, 255}, status);
}

}  // namespace fleshgolem::game
