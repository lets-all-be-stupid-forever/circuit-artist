Import "shared/comb_level.lua"

-- and.lua plus a print in _Setup (checks that Lua print survives --quiet).
local base_setup = _Setup
function _Setup(args)
  print("hello from setup")
  base_setup(args)
end

easyAddTest({
  cases = {
    {a=0, b=0, a_and_b=0, name='0 AND 0 = 0'},
    {a=1, b=0, a_and_b=0, name='0 AND 1 = 0'},
    {a=0, b=1, a_and_b=0, name='1 AND 0 = 0'},
    {a=1, b=1, a_and_b=1, name='1 AND 1 = 1'},
  },
  ports = {
    {name="a", width=1, input=false},
    {name="b", width=1, input=false},
    {name="a_and_b", width=1, input=true},
  }
})
