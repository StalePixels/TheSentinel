-- A picture of a landscape from its first place: $TS_NUMBER, $TS_CODE, and the angles
-- $TS_YAW and $TS_PITCH of the top left corner of the view. TS_SIGHTS=x,y shows them.
local T = dofile(os.getenv("TS_LUA") .. "/lib.lua")(...)
local yaw, pitch = tonumber(os.getenv("TS_YAW")), tonumber(os.getenv("TS_PITCH"))
local function signed(v) v = v % 65536 return v > 32767 and v - 65536 or v end
T.run(function()
  T.start(os.getenv("TS_NUMBER"), os.getenv("TS_CODE"))
  T.wait("the view", function()
    local x, y = signed(yaw - T.w("_view_yaw")), signed(pitch - T.w("_view_pitch"))
    local k = x > 256 and "D" or x < -256 and "S" or y > 256 and "L" or y < -256 and "M" or ""
    T.hold(k)
    return k == "" and T.b("_pans") == 0
  end, 60)
  T.loops(3)
  local x, y = (os.getenv("TS_SIGHTS") or ""):match("(%d+),(%d+)")
  if x then T.set("_sights", 1) T.set("_sights_x", x % 256) T.set("_sights_x", x // 256, 1) T.set("_sights_y", tonumber(y)) T.loops(2) end
  T.snap("view")
  T.frames(2)
  manager.machine:exit()
end)
