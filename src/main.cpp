#include "engine/application.h"
#include "game/game.h"

int main() {
    fleshgolem::game::Game game;
    fleshgolem::engine::Application application;
    return application.Run(game) ? 0 : 1;
}
