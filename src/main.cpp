// Used only while the SDK lacks quat_add_game(), which generates the entry
// point itself (quat-3d G17.1).

#include "cozy/engine_player.hpp"
#include "cozy/register.hpp"

#include <array>

int main(int argc, char** argv) {
    constexpr std::array<cozy::sdk::RegisterFn, 1> modules{&cozy::register_module};
    return cozy::sdk::run_player(argc, argv, modules);
}
