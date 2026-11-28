// Used only while the SDK lacks quat_add_game(), which generates the entry
// point itself (quat-3d G17.1).

#include "cozy/register.hpp"

#include <engine/game/player.hpp> // G17.1: player entry point, name not final

#include <array>

int main(int argc, char** argv) {
    constexpr std::array modules{&cozy::register_module};
    return engine::game::run_player(argc, argv, modules);
}
