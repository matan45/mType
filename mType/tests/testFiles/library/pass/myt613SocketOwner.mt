// MYT-613 (item 5): bootstrap of "MYT-613 an interpreter's teardown closes
// its own sockets only" (LibraryTestSuite_ProcessState.cpp). Declarations
// only. Opens a client socket handle; nothing is connected.
function openSocket(): int {
    return __net_socket_create();
}
