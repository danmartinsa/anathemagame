#pragma once

#include <string>
#include <vector>

namespace fleshgolem::engine {
class FrameAnimation {
   public:
    FrameAnimation() = default;
    FrameAnimation(std::vector<std::string> frames, float frameSeconds)
        : frames_(std::move(frames)), frameSeconds_(frameSeconds) {}

    void Advance(float dt) {
        if (frames_.size() < 2) return;
        elapsed_ += dt;
        while (elapsed_ >= frameSeconds_) {
            elapsed_ -= frameSeconds_;
            index_ = (index_ + 1) % frames_.size();
        }
    }

    void Reset() { elapsed_ = 0.0f; index_ = 0;};
    [[nodiscard]] const std::string& Current() const { return frames_[index_]; }

   private:
    std::vector<std::string> frames_;
    float frameSeconds_ = 0.15f;
    float elapsed_ = 0.0f;
    size_t index_ = 0;
};

}  // namespace fleshgolem::engine
