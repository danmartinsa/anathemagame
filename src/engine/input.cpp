#include "engine/input.h"

namespace fleshgolem::engine {

namespace {

// Numpad gives full 8-dir; arrows alias the 4 cardinals (standard keyboards
// have no diagonal arrows). Vi-keys skipped for now: 'b' collides with
// ToggleBodyScreen and rebinding (the real fix) isn't built yet.
Action ActionForKey(SDL_Keycode key) {
    switch (key) {
        case SDLK_KP_8:
        case SDLK_UP:
            return Action::MoveN;
        case SDLK_KP_9:
            return Action::MoveNE;
        case SDLK_KP_6:
        case SDLK_RIGHT:
            return Action::MoveE;
        case SDLK_KP_3:
            return Action::MoveSE;
        case SDLK_KP_2:
        case SDLK_DOWN:
            return Action::MoveS;
        case SDLK_KP_1:
            return Action::MoveSW;
        case SDLK_KP_4:
        case SDLK_LEFT:
            return Action::MoveW;
        case SDLK_KP_7:
            return Action::MoveNW;
        case SDLK_KP_5:
        case SDLK_PERIOD:
            return Action::Wait;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            return Action::Confirm;
        case SDLK_ESCAPE:
            return Action::Cancel;
        case SDLK_SPACE:
            return Action::EndTurn;
        case SDLK_B:
            return Action::ToggleBodyScreen;
        case SDLK_1:
            return Action::Quick1;
        case SDLK_2:
            return Action::Quick2;
        case SDLK_3:
            return Action::Quick3;
        case SDLK_4:
            return Action::Quick4;
        default:
            return Action::Count;  // sentinel: no binding
    }
}

}  // namespace

const char* ToString(Action action) {
    switch (action) {
        case Action::MoveN:
            return "MoveN";
        case Action::MoveNE:
            return "MoveNE";
        case Action::MoveE:
            return "MoveE";
        case Action::MoveSE:
            return "MoveSE";
        case Action::MoveS:
            return "MoveS";
        case Action::MoveSW:
            return "MoveSW";
        case Action::MoveW:
            return "MoveW";
        case Action::MoveNW:
            return "MoveNW";
        case Action::Wait:
            return "Wait";
        case Action::Confirm:
            return "Confirm";
        case Action::Cancel:
            return "Cancel";
        case Action::EndTurn:
            return "EndTurn";
        case Action::ToggleBodyScreen:
            return "ToggleBodyScreen";
        case Action::Quick1:
            return "Quick1";
        case Action::Quick2:
            return "Quick2";
        case Action::Quick3:
            return "Quick3";
        case Action::Quick4:
            return "Quick4";
        default:
            return "Unknown";
    }
}

void Input::HandleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            const Action action = ActionForKey(event.key.key);
            if (action != Action::Count) {
                held_[static_cast<size_t>(action)] = (event.type == SDL_EVENT_KEY_DOWN);
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
            mousePos_ = {event.motion.x, event.motion.y};
            mouseDelta_ += glm::vec2{event.motion.xrel, event.motion.yrel};
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button < kMouseButtonCount) {
                mouseHeld_[event.button.button] = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
            }
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            wheelDelta_ += event.wheel.y;
            break;
        default:
            break;
    }
}

void Input::EndFrame() {
    heldLastFrame_ = held_;
    mouseDelta_ = {0.0f, 0.0f};
    wheelDelta_ = 0.0f;
}

bool Input::Held(Action action) const { return held_[static_cast<size_t>(action)]; }

bool Input::Pressed(Action action) const {
    const size_t i = static_cast<size_t>(action);
    return held_[i] && !heldLastFrame_[i];
}

bool Input::MouseHeld(Uint8 button) const {
    return button < kMouseButtonCount && mouseHeld_[button];
}

}  // namespace fleshgolem::engine
