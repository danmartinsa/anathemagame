#pragma once

#include <SDL3/SDL.h>
#include <glm/vec2.hpp>

#include <array>

namespace fleshgolem::engine {

enum class Action {
    MoveN,
    MoveNE,
    MoveE,
    MoveSE,
    MoveS,
    MoveSW,
    MoveW,
    MoveNW,
    Wait,
    Confirm,
    Cancel,
    EndTurn,
    ToggleBodyScreen,
    Quick1,
    Quick2,
    Quick3,
    Quick4,
    Count,
};

const char* ToString(Action action);

// Consumes SDL events, exposes logical actions. Rebind table is a future
// addition (data/bindings.json); defaults below are hardcoded until a
// rebinding UI exists to make loading one worth the file I/O.
class Input {
   public:
    void HandleEvent(const SDL_Event& event);

    // Call once per frame, after the event pump, before reading input state
    // for the *next* frame. Snapshots "held" into "held last frame" so
    // Pressed() reflects a true edge and mouse/wheel deltas reset to zero.
    void EndFrame();

    [[nodiscard]] bool Held(Action action) const;
    [[nodiscard]] bool Pressed(Action action) const;

    [[nodiscard]] glm::vec2 MousePosition() const { return mousePos_; }
    [[nodiscard]] glm::vec2 MouseDelta() const { return mouseDelta_; }
    [[nodiscard]] bool MouseHeld(Uint8 button) const;
    [[nodiscard]] float WheelDelta() const { return wheelDelta_; }

   private:
    static constexpr size_t kActionCount = static_cast<size_t>(Action::Count);
    static constexpr size_t kMouseButtonCount = 6;  // SDL_BUTTON_LEFT..X2, 1-indexed

    std::array<bool, kActionCount> held_{};
    std::array<bool, kActionCount> heldLastFrame_{};
    std::array<bool, kMouseButtonCount> mouseHeld_{};

    glm::vec2 mousePos_{0.0f, 0.0f};
    glm::vec2 mouseDelta_{0.0f, 0.0f};
    float wheelDelta_ = 0.0f;
};

}  // namespace fleshgolem::engine
