-- Plays a plan of solve.c, $TS_PLAN, with the keys, from the menu to the secret code.
-- $TS_NUMBER is the landscape. The plan knows no time, so the enemies' clocks stand
-- still. The sights go to the last pixel by themselves.
local T = dofile(os.getenv("TS_LUA") .. "/lib.lua")(...)
local lines, code = {}, nil
for l in io.lines(os.getenv("TS_PLAN")) do
  local a, b, c = l:match("^(%d+) (%d+) (%d+)")
  if a then lines[#lines + 1] = { tonumber(a), tonumber(b), tonumber(c) } else code = l end
end
local names = { [0] = "R", [2] = "T", [3] = "B", [32] = "A", [33] = "Q", [34] = "H", [35] = "U" }
local function signed(v) v = v % 65536 return v > 32767 and v - 65536 or v end
local function place(l)
  return signed(l[2] - 8 - T.w("_view_yaw")) // 16, signed(T.w("_view_pitch") - l[3] - 8) // 16
end

local function go_to(l)
  T.set("_sights", 0)
  local x, y
  T.wait("the view", function()
    x, y = place(l)
    local k = x < 40 and "S" or x > 280 and "D" or y < 30 and "L" or y > 210 and "M" or ""
    T.hold(k)
    return k == "" and T.b("_pans") == 0
  end, 40)
  T.loops(2)
  T.wait("the view to stop", function() return T.b("_pans") == 0 end)
  x, y = place(l)
  T.set("_sights", 1)
  T.set("_sights_x", x % 256) T.set("_sights_x", x // 256, 1) T.set("_sights_y", y)
  T.frames(2)
end

-- which objects there are, and their types: an enemy can take what an action gave
local function objects() local h = 0 for i = 0, 127 do h = (h * 31 + T.b("_ob", i)) % 4294967291 end return h end

T.run(function()
  T.start(os.getenv("TS_NUMBER"), code, "preview")
  local start = T.now()
  T.still = emu.add_machine_frame_notifier(function() if T.b("_awake") == 1 then T.set("_awake", 0) end end)
  for i, l in ipairs(lines) do
    local e, p, o = T.b("_energy"), T.b("_player"), objects()
    if l[1] < 34 then go_to(l) end
    T.hold(names[l[1]])
    T.wait("the key", function() return T.b("play_c__held") == l[1] or T.b("_ended") ~= 0 end)
    T.hold("")
    if T.b("_ended") == 0 then T.loops(2) end
    local e2, p2 = T.b("_energy"), T.b("_player")
    if i % 6 == 0 or l[1] == 33 then T.snap(string.format("%02d", i)) end
    T.say(string.format("action %d: %s, energy %d to %d, player %d to %d", i, names[l[1]], e, e2, p, p2))
    if T.b("_ended") == 1 or (o == objects() and p == p2) then local r = "" for k = 0, 13 do r = r .. string.format("%02x ", T.b("_ray", k)) end
      T.say(string.format("the ray: %s, sights %d %d, view %04x %04x, wanted %04x %04x, asked %04x %04x", r, T.w("_sights_x"), T.b("_sights_y"), T.w("_view_yaw"), T.w("_view_pitch"), l[2], l[3] % 65536, T.w("_act", 1), T.w("_act", 3)))
      T.check("action " .. i, false, "no effect, ended " .. T.b("_ended")) T.snap("stuck") T.frames(2) manager.machine:exit() end
  end
  T.say(string.format("won in %.1f s", T.now() - start))
  T.wait("the secret code", function() return T.tile(3, 0) == 0x33 end)
  T.frames(5) T.snap("code")
  T.say(string.format("the next landscape is %02x%02x, code %02x%02x%02x%02x", T.b("_land_hi"), T.b("_land_lo"), T.b("_secret"), T.b("_secret", 1), T.b("_secret", 2), T.b("_secret", 3)))
  T.type(" ")
  T.wait("the title again", function() return T.tile(7, 30, 1) == 0x30 end)
  T.check("the landscape is won", true)
  T.frames(2)
  manager.machine:exit()
end)
