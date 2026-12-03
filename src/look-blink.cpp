#include "look-blink.hpp"
#include "mouse-tracking.hpp"
#include "ui.hpp"
#include <SDL_opengl.h>
#include <cmath>
#include <random>

static auto jitter() -> float // a robot that blinks like a metronome looks broken: 0.6-1.4 of the interval
{
  static auto rng = std::mt19937{std::random_device{}()};
  return std::uniform_real_distribution<float>{.6f, 1.4f}(rng);
}

LookBlink::LookBlink(MouseTracking &aMouseTracking, Lib &lib, Undo &aUndo, const std::filesystem::path &path)
  : Node(lib, aUndo, path.filename().string()),
    mouseTracking(aMouseTracking),
    sprite(lib, aUndo, path),
    nextEventTime(std::chrono::high_resolution_clock::now())
{
  mouseTracking.get().reg(*this);
}

LookBlink::~LookBlink()
{
  mouseTracking.get().unreg(*this);
}

auto LookBlink::sheet() -> SpriteSheet &
{
  return sprite;
}

auto LookBlink::blinkFrames(int open, int closedFrame) -> void
{
  openEyes = open;
  closedEyes = closedFrame;
}

auto LookBlink::do_clone() const -> std::shared_ptr<Node>
{
  return std::make_shared<LookBlink>(*this);
}

auto LookBlink::h() const -> float
{
  return sprite.h();
}

auto LookBlink::w() const -> float
{
  return sprite.w();
}

auto LookBlink::ingest(const glm::mat4 &, glm::vec2) -> void
{
  // the mouse moves nothing here: the eyes look where they are told
}

auto LookBlink::lookAt(glm::vec2 dir) -> void
{
  target = dir;
}

auto LookBlink::isTransparent(glm::vec2 v) const -> bool
{
  return sprite.isTransparent(v);
}

auto LookBlink::load(IStrm &strm) -> void
{
  ::deser(strm, *this);
  sprite.load(strm);
  Node::load(strm);
}

auto LookBlink::save(OStrm &strm) const -> void
{
  ::ser(strm, className);
  ::ser(strm, name);
  ::ser(strm, *this);
  sprite.save(strm);
  Node::save(strm);
}

auto LookBlink::render(float dt, Node *hovered, Node *selected) -> void
{
  offset += (target * radius - offset) * (1.f - std::exp(-dt * 14.f)); // a quick glance, not a jump
  glTranslatef(offset.x, offset.y, .0f);
  if (sprite.numFrames() > 0)
    sprite.frame((closed ? closedEyes : openEyes) % sprite.numFrames());
  sprite.render();
  Node::render(dt, hovered, selected);

  const auto now = std::chrono::high_resolution_clock::now();
  if (now > nextEventTime)
  {
    closed = !closed;
    const auto secs = closed ? blinkDuration : blinkEvery * jitter();
    nextEventTime = now + std::chrono::microseconds(static_cast<int64_t>(secs * 1'000'000));
  }
}

auto LookBlink::renderUi() -> void
{
  Node::renderUi();
  sprite.renderUi();
  ImGui::TableNextColumn();
  Ui::textRj("Open Eyes");
  ImGui::TableNextColumn();
  Ui::inputInt(undo, "##OpenEyes", openEyes);
  ImGui::TableNextColumn();
  Ui::textRj("Closed Eyes");
  ImGui::TableNextColumn();
  Ui::inputInt(undo, "##Closed", closedEyes);
  ImGui::TableNextColumn();
  Ui::textRj("Blink Every");
  ImGui::TableNextColumn();
  Ui::dragFloat(undo, "sec##BlinkEvery", blinkEvery, .1f, .01f, 120.f, "%.1f");
  ImGui::TableNextColumn();
  Ui::textRj("Duration");
  ImGui::TableNextColumn();
  Ui::dragFloat(undo, "sec##BlinkDuration", blinkDuration, .01f, .01f, 1.f, "%.3f");
  ImGui::TableNextColumn();
  Ui::textRj("Look Radius");
  ImGui::TableNextColumn();
  Ui::dragFloat(undo, "px##LookRadius", radius, .5f, 0.f, 200.f, "%.1f");
}
