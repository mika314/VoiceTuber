#pragma once
#include <functional>
#include <string>
#include <uv.h>

// A line-based control socket, for an avatar an AI drives instead of a microphone and a mouse (lets-play's Vera):
// one command per line ("mood joy", "look 0.4 -0.2", "look center"), handed to `Handler` on the app's loop.  The
// path comes from VOICETUBER_CONTROL.
class Control
{
public:
  using Handler = std::function<auto(const std::string &)->void>;
  Control(uv_loop_t *, std::string path, Handler);
  Control(const Control &) = delete;
  auto operator=(const Control &) -> Control & = delete;
  ~Control();

private:
  struct Client;
  uv_pipe_t server;
  std::string path;
  Handler handler;
  static auto onConnection(uv_stream_t *, int status) -> void;
};
