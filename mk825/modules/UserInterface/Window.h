#pragma once

#include "Abstract/Frame.h"

#include <cstddef>
#include <sys/types.h>

namespace mk825
{

// Image preview shown by a separate Qt process (mk825_viewer).
// The frame goes through shared memory, so an update is one memcpy plus a one-byte message.
// Channels: 1 = grey, 3 = RGB, 4 = RGBA.
class Window
{
    public:
        Window() = default;
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        // Opens the window if it is not open yet
        void show();
        void show(const Frame& frame);

        // Redraws the window from shared memory
        void reload();
        void reloadWith(const Frame& frame);

    private:
        void map(size_t pixel_bytes);
        void write(const Frame& frame);
        void spawn();
        void terminate();
        bool running();

        int _shm_fd = -1;
        void* _shm = nullptr;
        size_t _shm_size = 0;

        int _sock = -1;
        pid_t _pid = -1;
};

} // namespace mk825
