#pragma once

#include "engine/animation.h"

#include <glm/vec2.hpp>

namespace fleshgolem::game {
struct PlayerTag {};

struct GridPos {
    glm::ivec2 tile{0, 0};
};

struct RenderPos {
    glm::vec2 world{0.0f, 0.0f};
};

struct MoveTween {
    glm::vec2 from{0.0f, 0.0f};
    glm::vec2 to{0.0f, 0.0f};
    float t = 0.0f;
};

struct MoveCooldown {
    float remaining = 0.0f;
};

struct AnimatedSprite {
    engine::FrameAnimation walk;
    engine::FrameAnimation idle;
    bool moving = false;
};

}  // namespace fleshgolem::game
