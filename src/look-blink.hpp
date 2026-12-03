#pragma once
#include "mouse-sink.hpp"
#include "node.hpp"
#include "sprite-sheet.hpp"
#include <chrono>
#include <filesystem>
#include <functional>

// Eyes for an avatar an AI drives: a sprite sheet that blinks (an open and a closed frame) and slides up to `radius`
// pixels towards where it is told to look (the control socket's "look X Y", through MouseTracking), easing there like
// a glance.  A robot's eyes on a screen face, or any eyes drawn with their lids.
class LookBlink final : public Node, public MouseSink
{
public:
#define SER_PROP_LIST      \
  SER_PROP(openEyes);      \
  SER_PROP(closedEyes);    \
  SER_PROP(blinkEvery);    \
  SER_PROP(blinkDuration); \
  SER_PROP(radius);
  SER_DEF_PROPS()
#undef SER_PROP_LIST

  LookBlink(class MouseTracking &, Lib &, Undo &, const std::filesystem::path &);
  ~LookBlink() final;

  static constexpr const char *className = "LookBlink";

  auto sheet() -> SpriteSheet &;
  auto blinkFrames(int open, int closed) -> void;

private:
  std::reference_wrapper<MouseTracking> mouseTracking;
  SpriteSheet sprite;
  int openEyes = 0;
  int closedEyes = 1;
  float blinkEvery = 3.5f;
  float blinkDuration = .15f;
  float radius = 12.f;
  bool closed = false;
  std::chrono::high_resolution_clock::time_point nextEventTime;
  glm::vec2 target = {.0f, .0f};
  glm::vec2 offset = {.0f, .0f};

  auto do_clone() const -> std::shared_ptr<Node> final;
  auto h() const -> float final;
  auto ingest(const glm::mat4 &, glm::vec2) -> void final;
  auto isTransparent(glm::vec2) const -> bool final;
  auto load(IStrm &) -> void final;
  auto lookAt(glm::vec2 dir) -> void final;
  auto render(float dt, Node *hovered, Node *selected) -> void final;
  auto renderUi() -> void final;
  auto save(OStrm &) const -> void final;
  auto w() const -> float final;
};
