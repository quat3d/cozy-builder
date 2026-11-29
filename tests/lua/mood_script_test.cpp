// Runs tests/lua/mood_test.lua: the mood script's key handling against
// stand-ins for the engine's Lua tables, in the SDK's Lua 5.4 (the engine's
// sandbox and bindings are not installed; the player's own runs cover them).

#include <gtest/gtest.h>

#include <lua.hpp>

#include <filesystem>
#include <memory>
#include <string>

namespace cozy {
namespace {

const std::filesystem::path k_project{COZY_PROJECT_DIR};

struct LuaClose {
    void operator()(lua_State* state) const { lua_close(state); }
};

TEST(MoodScript, SeasonKeysHoldAndStep) {
    const std::unique_ptr<lua_State, LuaClose> lua{luaL_newstate()};
    ASSERT_NE(lua, nullptr);
    luaL_openlibs(lua.get());
    const std::string script = (k_project / "assets/scripts/cozy/mood.lua").generic_string();
    const std::string harness = (k_project / "tests/lua/mood_test.lua").generic_string();
    lua_createtable(lua.get(), 1, 0);
    lua_pushstring(lua.get(), script.c_str());
    lua_rawseti(lua.get(), -2, 1);
    lua_setglobal(lua.get(), "arg");
    const int status = luaL_dofile(lua.get(), harness.c_str());
    EXPECT_EQ(status, LUA_OK) << (status == LUA_OK ? "" : lua_tostring(lua.get(), -1));
}

} // namespace
} // namespace cozy
