-- Mood glue (design §5.9): scrub the time of day and pause the day cycle.
local Mood = {
    properties = { scrub_hours_per_s = 2.0, day_cycle_scale = 120.0 },
}

function Mood:on_start()
    local scale = time.clock().time_scale
    self.cycle_scale = scale > 0 and scale or self.day_cycle_scale
end

function Mood:on_update(dt)
    local step = 0
    if input.action("mood.time_later") then step = step + 1 end
    if input.action("mood.time_earlier") then step = step - 1 end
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
end

return Mood
