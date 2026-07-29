#include "engine/application.h"
#include "engine/rng.h"
#include "game/game.h"

int main() {
#ifndef NDEBUG
    fleshgolem::engine::RngSelfTest();
#endif

    fleshgolem::game::Game game;
    fleshgolem::engine::Application application;
    return application.Run(game) ? 0 : 1;
}
