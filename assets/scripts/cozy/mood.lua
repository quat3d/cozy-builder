-- Mood glue (design §5.9, §5.16): scrub the time of day, pause the day
-- cycle, hold the season and step to the next one.
local Mood = {
    properties = { scrub_hours_per_s = 2.0, day_cycle_scale = 120.0 },
}

local NEXT_SEASON = { spring = "summer", summer = "autumn", autumn = "winter", winter = "spring" }

function Mood:on_start()
    local scale = time.clock().time_scale
    self.cycle_scale = scale > 0 and scale or self.day_cycle_scale
    local s = season.get()
    self.season_mode = (s.in_scene and s.mode ~= "manual") and s.mode or "independent"
end

function Mood:update_day()
    local step = 0
    if input.action("mood.time_later") then step = step + 1 end
    if input.action("mood.time_earlier") then step = step - 1 end
    return step
end

function Mood:on_update(dt)
    local step = self:update_day()
    if step ~= 0 then
        time.skip(step * self.scrub_hours_per_s * dt)
    end
    if input.action_pressed("mood.day_cycle") then
        local clock = time.clock()
        if clock.time_scale > 0 then
            self.cycle_scale = clock.time_scale
            time.set_clock({ time_scale = 0 })
        else
            time.set_clock({ time_scale = self.cycle_scale })
        end
    end
    -- "Hold this season": manual holds the year phase; releasing returns to
    -- the mode the scene ran in.
    if input.action_pressed("mood.season_hold") then
        local s = season.get()
        if s.mode == "manual" then
            season.set({ mode = self.season_mode })
        else
            self.season_mode = s.mode
            season.set({ mode = "manual" })
        end
    end
    if input.action_pressed("mood.season_next") then
        local s = season.get()
        season.set({ season = NEXT_SEASON[s.season] or "spring" })
    end
end

return Mood
