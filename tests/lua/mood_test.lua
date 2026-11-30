-- Drives assets/scripts/cozy/mood.lua against stand-ins for the engine's
-- Lua `input`, `time` and `season` tables (quat-3d docs/scripting.md), one
-- frame per on_update. Run by tests/lua/mood_script_test.cpp; arg[1] is the
-- script's path. Any failed assert fails the test.

local state = { mode = "independent", season = "spring", in_scene = true }
local held = {}
local sets = {}

input = {
    action = function(name) return held[name] == true end,
    action_pressed = function(name) return held[name] == true end,
}
time = {
    clock = function() return { time_scale = 120 } end,
    skip = function() end,
    set_clock = function() end,
}
season = {
    get = function()
        return { in_scene = state.in_scene, mode = state.mode, season = state.season }
    end,
    set = function(fields)
        sets[#sets + 1] = fields
        if fields.mode then state.mode = fields.mode end
        if fields.season then state.season = fields.season end
        return season.get()
    end,
}

local Mood = dofile(arg[1])
local mood = setmetatable({ scrub_hours_per_s = 2.0, day_cycle_scale = 120.0 }, { __index = Mood })
mood:on_start()

local function frame(action)
    held = action and { [action] = true } or {}
    mood:on_update(1 / 60)
end

-- No key: nothing changes.
frame(nil)
assert(#sets == 0, "season.set called without a key")

-- H holds the season (manual), H again returns to the scene's mode.
frame("mood.season_hold")
assert(state.mode == "manual", "H should hold the season, mode is " .. state.mode)
frame("mood.season_hold")
assert(state.mode == "independent", "H again should release, mode is " .. state.mode)

-- A scene that runs in clock mode returns to clock mode.
state.mode = "clock"
frame("mood.season_hold")
assert(state.mode == "manual")
frame("mood.season_hold")
assert(state.mode == "clock", "release should restore clock mode, got " .. state.mode)

-- N steps through the year and wraps from winter to spring.
state.mode = "independent"
local expected = { "summer", "autumn", "winter", "spring" }
for _, name in ipairs(expected) do
    frame("mood.season_next")
    assert(state.season == name, "N should step to " .. name .. ", got " .. state.season)
end
assert(sets[#sets].mode == nil, "N must not change the season mode")
