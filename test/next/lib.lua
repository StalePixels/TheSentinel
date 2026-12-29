-- What the probes share: the program's variables by name.
-- A probe starts with: local T = dofile(os.getenv("TS_LUA") .. "/lib.lua")(...)
return function(pinesy)
  local T, map = {}, {}
  for l in io.lines(os.getenv("TS_MAP")) do
    local n, a, s = l:match("^([%w_]+)%s+= %$(%x+) ; addr, %a+, %w*, [%w_]*, ([%w_]*),")
    if n then map[n] = { tonumber(a, 16) % 65536, s } end
  end
  local main = { [0] = 0, 1, 10, 11, 4, 5, 0, 1 }
  T.ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
  T.space = manager.machine.devices[":maincpu"].spaces["program"]
  -- the place of a variable in RAM
  function T.where(name, ofs)
    local m = map[name] or error("the map has no " .. name)
    local a, bank, half = m[1] + (ofs or 0), m[2]:match("BANK_(%d+)_?([LH]?)")
    local page = bank and 2 * bank + (half == "H" and 1 or half == "L" and 0 or (a - 0xC000) // 0x2000) or main[a // 0x2000]
    return 0x40000 + page * 0x2000 + a % 0x2000
  end
  function T.addr(name) return (map[name] or error("the map has no " .. name))[1] end
  function T.b(name, ofs) return pinesy.ram_read(T.where(name, ofs), 1):byte() end
  function T.at(place) return pinesy.ram_read(place, 1):byte() end
  function T.w(name, ofs) return T.b(name, ofs) + 256 * T.b(name, (ofs or 0) + 1) end
  function T.set(name, v, ofs) T.ram:write(T.where(name, ofs), v) end
  function T.now() return manager.machine.time:as_double() end
  function T.say(s) print(string.format("harness: probe %.3f %s", T.now(), s)) end
  function T.check(what, ok, found)
    print(string.format("harness: expect %s, found %s: %s", what, tostring(found == nil and ok or found), ok and "MATCH" or "DIFFERENT"))
  end
  -- keys that the script holds down: the ports of the Spectrum's rows
  local keys, held, at = {}, {}, { "^ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "_LKJH", " $MNB" }
  for r, cs in ipairs(at) do for c = 1, 5 do keys[cs:sub(c, c)] = { r - 1, c - 1 } end end
  T.tap = manager.machine.devices[":maincpu"].spaces["io"]:install_read_tap(0x0000, 0xFFFF, "keys", function(port, data)
    if port % 256 ~= 0xFE then return end
    for _, k in pairs(held) do if (port >> (8 + k[1])) % 2 == 0 then data = data & ~(1 << k[2]) end end
    return data
  end)
  -- exactly these keys are down now
  function T.hold(list) held = {} for i = 1, #list do held[i] = keys[list:sub(i, i)] end end
  -- a program of steps: co(function) runs it, and T.wait gives a frame to the machine
  function T.wait(what, f, limit)
    local t = T.now()
    while not f() do
      if T.now() - t > (limit or 30) then T.check("waiting for " .. what, false) manager.machine:exit() end
      coroutine.yield()
    end
  end
  function T.frames(n) for _ = 1, n do coroutine.yield() end end
  function T.run(f)
    local c = coroutine.create(f)
    T.keep = emu.add_machine_frame_notifier(function()
      if coroutine.status(c) == "dead" then return end
      local ok, why = coroutine.resume(c)
      if not ok then T.check("the probe", false, why) manager.machine:exit() end
    end)
  end
  -- the screens before a landscape, up to its first view. The code is 8 digits
  function T.tile(x, y, colour) return T.at(0x40000 + 11 * 0x2000 + (y * 40 + x) * 2 + (colour or 0)) end
  function T.type(c) T.frames(4) T.hold(c) T.frames(6) T.hold("") T.frames(6) end
  function T.start(number, code, preview)
    T.wait("the menu", function() return T.tile(4, 30, 1) == 0x10 end, 60)
    T.type("1")
    T.wait("the title", function() return T.tile(7, 30, 1) == 0x30 end)
    T.type(" ")
    T.wait("the number", function() return T.tile(1, 0) == 0x2C end)
    for d in number:gmatch("%d") do T.type(d) end
    T.type("_")
    if tonumber(number) ~= 0 then
      T.wait("the code", function() return T.tile(1, 0) == 0x33 end)
      for d in code:gmatch("%d") do T.type(d) end
      T.type("_")
    end
    T.wait("the landscape", function() return T.tile(7, 30, 1) == 0x30 end)
    T.frames(5)
    if preview then T.snap(preview) end
    T.type(" ")
    T.wait("the game", function() return T.b("_clocks_run") == 1 end)
  end
  -- the main loop takes a random number each time round
  local function rnd() return T.w("_rnd") * 65536 + T.w("_rnd", 2) end
  function T.loops(n) for _ = 1, n do local r = rnd() T.wait("the loop of the game", function() return rnd() ~= r end) end end
  function T.snap(name) manager.machine.screens[":screen"]:snapshot("snap-" .. name .. ".png") end
  return T
end
