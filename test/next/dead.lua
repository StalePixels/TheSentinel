-- One action wakes the enemies. Then the player stands still until it is dead.
local T = dofile(os.getenv("TS_LUA") .. "/lib.lua")(...)
T.run(function()
  T.start("0000")
  T.hold("U") T.frames(8) T.hold("")
  local start = T.now()
  T.set("_energy", 5)
  local seen = {}
  T.wait("the end", function()
    local w, n = T.b("_watch"), T.b("_energy")
    if w ~= seen.w then seen.w = w T.say(string.format("%.1f s: watched %02x, energy %d", T.now() - start, w, n)) if w ~= 0 and not seen.snap then seen.snap = true T.snap("watched") end end
    if n ~= seen.n then seen.n = n T.say(string.format("%.1f s: energy %d", T.now() - start, n)) end
    return T.b("_ended") == 1
  end, 300)
  T.say(string.format("dead after %.1f s, killer %d", T.now() - start, T.b("_killer")))
  T.frames(60) T.snap("dying")
  T.frames(60) T.snap("killer")
  T.wait("the same landscape", function() return T.tile(7, 30, 1) == 0x30 end)
  T.check("the landscape comes again", T.b("_land_lo") == 0)
  T.frames(2)
  manager.machine:exit()
end)
