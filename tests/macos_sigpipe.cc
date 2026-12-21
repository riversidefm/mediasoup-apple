// MAC-1385: a failed write during ICE checks must leave the host process alive.
#include "rtc_base/physical_socket_server.h"

#include <err.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <memory>
#include <string_view>

static void CheckSend(rtc::Socket& socket, int result) {
  const int error = errno;
  const int socket_error = socket.GetError();
  if (result != -1 || error != EPIPE || socket_error != EPIPE) {
    errx(1, "expected -1 and EPIPE, got %d, errno %d, WebRTC error %d",
         result, error, socket_error);
  }
}

static void ClosedPeer(rtc::PhysicalSocketServer& server) {
  int pair[2];
  if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair)) err(1, "socketpair");
  std::unique_ptr<rtc::Socket> client(server.WrapSocket(pair[0]));
  if (!client) errx(1, "WrapSocket failed");
  if (close(pair[1])) err(1, "close peer");
  CheckSend(*client, client->Send("x", 1));
}

static void Loopback(rtc::PhysicalSocketServer& server, int type) {
  std::unique_ptr<rtc::Socket> client(server.CreateSocket(AF_INET, type));
  if (!client) errx(1, "CreateSocket failed");
  const int fd = static_cast<rtc::PhysicalSocket*>(client.get())->GetSocketFD();
  const int peer = socket(AF_INET, type, 0);
  if (peer < 0) err(1, "socket");
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_len = sizeof(addr);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  auto* address = reinterpret_cast<sockaddr*>(&addr);
  socklen_t size = sizeof(addr);
  if (bind(peer, address, size)) err(1, "bind");
  if (getsockname(peer, address, &size)) err(1, "getsockname");
  if (type == SOCK_STREAM && listen(peer, 1)) err(1, "listen");
  if (connect(fd, address, size) && errno != EINPROGRESS) err(1, "connect");
  int accepted = -1;
  if (type == SOCK_STREAM) {
    accepted = accept(peer, nullptr, nullptr);
    if (accepted < 0) err(1, "accept");
  }

  // Force EPIPE on the next send without racing TCP teardown or needing a VPN.
  if (shutdown(fd, SHUT_WR)) err(1, "shutdown");
  if (type == SOCK_STREAM) {
    CheckSend(*client, client->Send("x", 1));
    close(accepted);
  } else {
    rtc::SocketAddress destination("127.0.0.1", ntohs(addr.sin_port));
    CheckSend(*client, client->SendTo("x", 1, destination));
  }
  close(peer);

  // Ignoring SIGPIPE process-wide would also keep the send alive.
  int enabled = 0;
  size = sizeof(enabled);
  if (getsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &enabled, &size)) {
    err(1, "getsockopt");
  }
  if (!enabled) errx(1, "SO_NOSIGPIPE was not set on the WebRTC socket");
}

int main(int argc, char** argv) {
  if (argc != 2) errx(1, "expected closed-peer, tcp or udp");
  sigset_t signals;
  sigemptyset(&signals);
  sigaddset(&signals, SIGPIPE);
  if (signal(SIGPIPE, SIG_DFL) == SIG_ERR ||
      sigprocmask(SIG_UNBLOCK, &signals, nullptr)) {
    err(1, "restore default SIGPIPE handling");
  }
  alarm(5);
  rtc::PhysicalSocketServer server;
  const std::string_view test(argv[1]);
  if (test == "closed-peer") {
    ClosedPeer(server);
  } else if (test == "tcp") {
    Loopback(server, SOCK_STREAM);
  } else if (test == "udp") {
    Loopback(server, SOCK_DGRAM);
  } else {
    errx(1, "unknown test %s", argv[1]);
  }
}
