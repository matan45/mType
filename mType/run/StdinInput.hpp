#pragma once

#include <atomic>
#include <string>
#include <thread>

/**
 * MYT-757: the standard input of a debug session. A thread that waits for its
 * next command can be ended: a client keeps the pipe open until the program
 * has ended, and the program used to wait for that thread.
 */
class StdinInput
{
public:
    // Waits for input. Empty at its end, and after endReader() once all that
    // had arrived is read.
    std::string receive();

    // Ends the thread that calls receive() and joins it.
    void endReader(std::thread& reader);

private:
    std::atomic<bool> ending{false};
    std::atomic<bool> waiting{false};
};
