#pragma once
#include <optional>
#include <functional>
#include "mouse-sink.hpp"
#include "uv.hpp"
#include <vector>

class MouseTracking
{
public:
  MouseTracking(uv::Uv &);
  auto reg(MouseSink &) -> void;
  auto unreg(MouseSink &) -> void;
  // A direction to look in instead of following the mouse (the control socket's "look"); nullopt follows it again.
  auto look(std::optional<glm::vec2>) -> void;

private:
  uv::Prepare prepare;
  std::vector<std::reference_wrapper<MouseSink>> mouseSinks;
  std::optional<glm::vec2> lookDir;
  auto tick() -> void;
};
