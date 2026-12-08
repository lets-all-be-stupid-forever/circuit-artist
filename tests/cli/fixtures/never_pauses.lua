-- Declares the same ports as and.lua, but _Update never calls Pause() or
-- NotifyLevelComplete(), so the run can only end by timeout.
function _Setup()
  AddPortOut(1, "a")
  AddPortOut(1, "b")
  AddPortIn(1, "a_and_b")
end

function _Start()
end

function _Update()
  WritePort(0, 1)
  WritePort(1, 1)
end
