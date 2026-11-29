// The native player's entry point (quat-3d G17.1). Built only when the SDK
// has game modules; with v0.1.0 the game runs on the SDK's quat-player.

#include "cozy/engine_player.hpp"
#include "cozy/register.hpp"

#include <array>

int main(int argc, char** argv) {
    constexpr std::array<cozy::sdk::RegisterFn, 1> modules{&cozy::register_module};
    return cozy::sdk::run_player(argc, argv, modules);
}
