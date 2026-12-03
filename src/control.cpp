#include "control.hpp"
#include <spdlog/spdlog.h>
#include <unistd.h>

struct Control::Client
{
  uv_pipe_t pipe;
  std::string buf;
  Control *control;
};

Control::Control(uv_loop_t *loop, std::string aPath, Handler aHandler)
  : path(std::move(aPath)), handler(std::move(aHandler))
{
  uv_pipe_init(loop, &server, 0);
  server.data = this;
  ::unlink(path.c_str()); // a stale socket from an earlier run
  if (const auto r = uv_pipe_bind(&server, path.c_str()); r != 0)
  {
    SPDLOG_ERROR("control socket {}: {}", path, uv_strerror(r));
    return;
  }
  if (const auto r = uv_listen(reinterpret_cast<uv_stream_t *>(&server), 8, onConnection); r != 0)
  {
    SPDLOG_ERROR("control socket {}: {}", path, uv_strerror(r));
    return;
  }
  SPDLOG_INFO("control socket {}", path);
}

Control::~Control()
{
  uv_close(reinterpret_cast<uv_handle_t *>(&server), nullptr);
  ::unlink(path.c_str());
}

auto Control::onConnection(uv_stream_t *srv, int status) -> void
{
  if (status < 0)
    return;
  auto client = new Client{};
  client->control = static_cast<Control *>(srv->data);
  uv_pipe_init(srv->loop, &client->pipe, 0);
  client->pipe.data = client;
  auto close = [](uv_handle_t *h) { delete static_cast<Client *>(h->data); };
  if (uv_accept(srv, reinterpret_cast<uv_stream_t *>(&client->pipe)) != 0)
  {
    uv_close(reinterpret_cast<uv_handle_t *>(&client->pipe), close);
    return;
  }
  uv_read_start(
    reinterpret_cast<uv_stream_t *>(&client->pipe),
    [](uv_handle_t *, size_t suggested, uv_buf_t *buf) {
      buf->base = new char[suggested];
      buf->len = suggested;
    },
    [](uv_stream_t *stream, ssize_t n, const uv_buf_t *buf) {
      auto c = static_cast<Client *>(stream->data);
      if (n > 0)
      {
        c->buf.append(buf->base, static_cast<size_t>(n));
        for (auto pos = c->buf.find('\n'); pos != std::string::npos; pos = c->buf.find('\n'))
        {
          auto line = c->buf.substr(0, pos);
          c->buf.erase(0, pos + 1);
          if (!line.empty() && line.back() == '\r')
            line.pop_back();
          if (!line.empty())
            c->control->handler(line);
        }
      }
      delete[] buf->base;
      if (n < 0)
      {
        if (!c->buf.empty()) // a last line without its newline
          c->control->handler(c->buf);
        uv_close(reinterpret_cast<uv_handle_t *>(&c->pipe),
                 [](uv_handle_t *h) { delete static_cast<Client *>(h->data); });
      }
    });
}
