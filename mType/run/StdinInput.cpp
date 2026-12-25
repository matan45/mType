#include "StdinInput.hpp"

#include <cstddef>

#ifdef _WIN32
#include <windows.h>  // Must come last — defines min/max macros that conflict with STL.
#else
#include <cerrno>
#include <sys/select.h>
#include <unistd.h>
#endif

namespace
{
    constexpr std::size_t CHUNK_SIZE = 4096;
}

#ifdef _WIN32

namespace
{
    // Whether a pipe has something to read. Asked at the end only: VS Code's
    // pipes are read by waiting for them.
    bool hasArrived(HANDLE input)
    {
        DWORD available = 0;
        return PeekNamedPipe(input, nullptr, 0, nullptr, &available, nullptr) && available > 0;
    }
}

std::string StdinInput::receive()
{
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    std::string chunk(CHUNK_SIZE, '\0');
    while (!ending || hasArrived(input))
    {
        DWORD received = 0;
        waiting = true;
        const bool isRead = ReadFile(input, chunk.data(), static_cast<DWORD>(chunk.size()), &received, nullptr) != 0;
        const DWORD error = isRead ? ERROR_SUCCESS : GetLastError();
        waiting = false;
        if (error == ERROR_OPERATION_ABORTED) continue;  // by endReader()
        chunk.resize(received);
        return chunk;
    }
    return {};
}

void StdinInput::endReader(std::thread& reader)
{
    ending = true;
    // Again and again: a wait that is only about to begin is not cancelled.
    while (WaitForSingleObject(reader.native_handle(), 1) == WAIT_TIMEOUT)
    {
        if (waiting) CancelSynchronousIo(reader.native_handle());
    }
    reader.join();
}

#else

std::string StdinInput::receive()
{
    std::string chunk(CHUNK_SIZE, '\0');
    while (true)
    {
        const bool isLastLook = ending;
        fd_set input;
        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);
        timeval timeout{};
        timeout.tv_usec = isLastLook ? 0 : 10'000;

        const int ready = select(STDIN_FILENO + 1, &input, nullptr, nullptr, &timeout);
        if (ready > 0)
        {
            const ssize_t received = read(STDIN_FILENO, chunk.data(), chunk.size());
            if (received < 0 && errno == EINTR) continue;
            chunk.resize(received > 0 ? static_cast<std::size_t>(received) : 0);
            return chunk;
        }
        if (isLastLook || (ready < 0 && errno != EINTR)) return {};
    }
}

void StdinInput::endReader(std::thread& reader)
{
    ending = true;
    reader.join();
}

#endif
