#pragma once
#include <glm/glm.hpp>

class MouseSink
{
public:
  virtual ~MouseSink() = default;
  virtual auto ingest(const glm::mat4 &projMat, glm::vec2) -> void = 0;
  // Where to look, when something other than the mouse decides (the control socket): -1..1 each way, y up; a sink
  // that has no use for it ignores it.
  virtual auto lookAt(glm::vec2 /*dir*/) -> void {}
};
