#pragma once

#include <glm/vec2.hpp>
#include "glm/detail/qualifier.hpp"
#include "glm/simd/platform.h"

namespace fleshgolem::engine {

// World<->screen transform, pan, and stepped zoom. Bounds-clamping and
// smooth follow-target are deferred: both need a Map/target entity that
// doesn't exist until Stage 1 — add them there instead of guessing the
// interface now.
class Camera {
   public:
    Camera(float viewportWidth, float viewportHeight) : viewport_(viewportWidth, viewportHeight) {}

    void Pan(glm::vec2 deltaWorld) { center_ += deltaWorld; }
    void CenterOn(glm::vec2 worldPos) { center_ = worldPos; }
    void ZoomIn() { SetZoomStep(zoomStep_ + 1); }
    void ZoomOut() { SetZoomStep(zoomStep_ - 1); }

    [[nodiscard]] glm::vec2 WorldToScreen(glm::vec2 world) const {
        return (world - center_) * zoom() + viewport_ * 0.5f;
    }

    [[nodiscard]] glm::vec2 ScreenToWorld(glm::vec2 screen) const {
        return (screen - viewport_ * 0.5f) / zoom() + center_;
    }

    [[nodiscard]] float zoom() const { return kZoomSteps[static_cast<size_t>(zoomStep_)]; }
    [[nodiscard]] glm::vec2 center() const { return center_; }

   private:
    static constexpr float kZoomSteps[] = {1.0f, 2.0f, 3.0f};
    static constexpr int kZoomStepCount = 3;

    void SetZoomStep(int step) {
        zoomStep_ = step < 0 ? 0 : (step >= kZoomStepCount ? kZoomStepCount - 1 : step);
    }

    glm::vec2 center_{0.0f, 0.0f};
    glm::vec2 viewport_;
    int zoomStep_ = 0;
};

}  // namespace fleshgolem::engine
