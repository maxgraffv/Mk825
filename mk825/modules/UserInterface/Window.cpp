#include "UserInterface/Window.h"
#include "UserInterface/SharedFrame.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

#include <fcntl.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace mk825
{

namespace
{

constexpr size_t kDefaultPixelBytes = 1920 * 1080 * 3;

#if defined(__APPLE__)
// macOS: SIGPIPE is disabled per socket with SO_NOSIGPIPE (see spawn())
constexpr int kSendFlags = 0;
#else
// Linux: no SO_NOSIGPIPE, SIGPIPE is disabled per call instead
constexpr int kSendFlags = MSG_NOSIGNAL;
#endif

[[noreturn]] void fail(const char* what)
{
    throw std::runtime_error(std::string("Window: ") + what + ": " + std::strerror(errno));
}

ui::SharedFrameHeader* header(void* shm)
{
    return static_cast<ui::SharedFrameHeader*>(shm);
}

} // namespace

Window::~Window()
{
    terminate();
    if (_shm)
        munmap(_shm, _shm_size);
    if (_shm_fd >= 0)
        ::close(_shm_fd);
}

void Window::show()
{
    if (!_shm)
        map(kDefaultPixelBytes);
    if (!running())
        spawn();
}

void Window::show(const Frame& frame)
{
    write(frame);
    if (running())
        reload();
    else
        show();
}

void Window::reload()
{
    if (!running())
        return;
    // Non-blocking: if the viewer has not read earlier messages yet, it will pick up this frame anyway
    const char msg = 'r';
    send(_sock, &msg, 1, kSendFlags);
}

void Window::reloadWith(const Frame& frame)
{
    write(frame);
    reload();
}

void Window::map(size_t pixel_bytes)
{
    if (_shm) {
        munmap(_shm, _shm_size);
        ::close(_shm_fd);
        _shm = nullptr;
        _shm_fd = -1;
    }

    // The name is only used to create the segment; the viewer gets the descriptor itself
    static int counter = 0;
    char name[32];
    std::snprintf(name, sizeof(name), "/mk825.%d.%d", getpid(), counter++);

    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0)
        fail("shm_open");
    shm_unlink(name);

    // Keep it away from fd 3, which is where the viewer expects it
    _shm_fd = fcntl(fd, F_DUPFD_CLOEXEC, 10);
    ::close(fd);
    if (_shm_fd < 0)
        fail("fcntl");

    _shm_size = ui::kPixelOffset + pixel_bytes;
    if (ftruncate(_shm_fd, static_cast<off_t>(_shm_size)) < 0)
        fail("ftruncate");

    _shm = mmap(nullptr, _shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, _shm_fd, 0);
    if (_shm == MAP_FAILED) {
        _shm = nullptr;
        fail("mmap");
    }
}

void Window::write(const Frame& frame)
{
    const size_t bytes = static_cast<size_t>(frame.size());

    // The viewer maps a fixed size, so a bigger frame needs a new segment and a new viewer
    bool respawn = false;
    if (!_shm || ui::kPixelOffset + bytes > _shm_size) {
        respawn = running();
        terminate();
        map(std::max(bytes, kDefaultPixelBytes));
    }

    auto* h = header(_shm);
    const uint32_t seq = h->seq.load(std::memory_order_relaxed);
    h->seq.store(seq + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);

    h->width.store(frame.width(), std::memory_order_relaxed);
    h->height.store(frame.height(), std::memory_order_relaxed);
    h->channels.store(frame.channels(), std::memory_order_relaxed);
    std::memcpy(static_cast<uint8_t*>(_shm) + ui::kPixelOffset, frame.data(), bytes);

    h->seq.store(seq + 2, std::memory_order_release);

    if (respawn)
        spawn();
}

void Window::spawn()
{
    int sv[2];
#if defined(__APPLE__)
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0)
        fail("socketpair");

    const int on = 1;
    setsockopt(sv[0], SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#else
    // No POSIX_SPAWN_CLOEXEC_DEFAULT on Linux, so the parent's ends must be close-on-exec.
    // Otherwise the viewer inherits sv[0], never sees EOF and terminate() hangs in waitpid().
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv) < 0)
        fail("socketpair");
#endif
    fcntl(sv[0], F_SETFL, O_NONBLOCK);

    // Viewer gets only stdin (socket), stdout, stderr and fd 3 (shared memory).
    // dup2 clears close-on-exec on the target, so fds 0 and 3 survive exec on both systems.
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, sv[1], 0);
#if defined(__APPLE__)
    posix_spawn_file_actions_addinherit_np(&actions, 1);
    posix_spawn_file_actions_addinherit_np(&actions, 2);
#endif
    // On Linux stdout and stderr are inherited by default
    posix_spawn_file_actions_adddup2(&actions, _shm_fd, 3);

    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
#if defined(__APPLE__)
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_CLOEXEC_DEFAULT);
#endif

    std::string size = std::to_string(_shm_size);
    char* argv[] = {const_cast<char*>(MK825_VIEWER_PATH), size.data(), nullptr};

    const int err = posix_spawn(&_pid, MK825_VIEWER_PATH, &actions, &attr, argv, environ);

    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);
    ::close(sv[1]);

    if (err != 0) {
        ::close(sv[0]);
        _pid = -1;
        errno = err;
        fail("posix_spawn " MK825_VIEWER_PATH);
    }
    _sock = sv[0];
}

void Window::terminate()
{
    // Closing the socket makes the viewer quit
    if (_sock >= 0) {
        ::close(_sock);
        _sock = -1;
    }
    if (_pid > 0) {
        waitpid(_pid, nullptr, 0);
        _pid = -1;
    }
}

bool Window::running()
{
    if (_pid <= 0)
        return false;
    if (waitpid(_pid, nullptr, WNOHANG) == 0)
        return true;

    // The user closed the window
    _pid = -1;
    if (_sock >= 0) {
        ::close(_sock);
        _sock = -1;
    }
    return false;
}

} // namespace mk825
