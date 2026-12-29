-- The view turns in all four directions, with the enemies awake. For each way: the
-- frames in which the picture moved, and those in which it stood still while the key
-- was down. $TS_NUMBER and $TS_CODE are the landscape.
local T = dofile(os.getenv("TS_LUA") .. "/lib.lua")(...)
T.run(function()
  T.start(os.getenv("TS_NUMBER") or "0000", os.getenv("TS_CODE"))
  T.set("_awake", 1)
  T.check("the clock knows the frame rate", T.b("system_c__is_60") == (os.getenv("TS_HZ") == "60" and 1 or 0))
  local steps, frames, t = 0, 0, T.now()
  local s, f = T.b("_steps"), T.b("_frames")
  T.wait("5 seconds", function()
    local s2, f2 = T.b("_steps"), T.b("_frames")
    steps, frames, s, f = steps + (s2 - s) % 256, frames + (f2 - f) % 256, s2, f2
    return T.now() - t >= 5
  end)
  T.check("50 steps in a second", steps > 240 and steps < 255, steps .. " steps and " .. frames .. " frames in 5 s")
  local all, still = 0, 0
  for _, way in ipairs({ { "D", "right" }, { "S", "left" }, { "L", "up" }, { "M", "down" }, { "L", "up again" } }) do
    T.set("_energy", 40)
    T.hold(way[1])
    local yaw, pitch, moved, stood, last = T.w("_view_yaw"), T.w("_view_pitch"), 0, 0, 0
    for _ = 1, 250 do
      coroutine.yield()
      local y, p = T.w("_view_yaw"), T.w("_view_pitch")
      if y ~= yaw or p ~= pitch then moved = moved + 1 stood = stood + last last = 0 else last = last + 1 end
      yaw, pitch = y, p
    end
    T.hold("")
    T.wait("the view to stop", function() return T.b("_pans") == 0 end)
    all, still = all + moved, still + stood
    T.say(string.format("%s: %d frames moved, %d stood still", way[2], moved, stood))
    T.snap(way[2]:gsub(" ", "-"))
  end
  T.check("the picture moves in most frames", still * 3 < all, still .. " of " .. all + still .. " stood still")
  T.frames(2)
  manager.machine:exit()
end)
