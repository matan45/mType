#pragma once
// The platform's HTTP client, socket and server classes, as HttpClientImpl,
// SocketImpl and SocketServerImpl (split out of NetNatives.cpp for MYT-644,
// which put the TCP server natives in NetNatives_Server.cpp).
//
// Include it after NetNatives.hpp and before other project headers: it drops
// the VOID macro <windows.h> defines.
// Platform-specific network implementations
#ifdef _WIN32
#   ifndef WIN32_LEAN_AND_MEAN
#       define WIN32_LEAN_AND_MEAN
#   endif
#   ifndef NOMINMAX
#       define NOMINMAX
#   endif
#   include "WinHttpClient.hpp"
#   include "WinSocket.hpp"
#   include "WinSockInit.hpp"
#   include <winsock2.h>
#   include <ws2tcpip.h>
    // <windows.h> (pulled in by winsock2.h) defines VOID as a macro for `void`,
    // which collides with our ValueType::VOID enumerator referenced in headers
    // included below. Drop it before any project headers see it.
#   ifdef VOID
#       undef VOID
#   endif
    using HttpClientImpl    = net::WinHttpClient;
    using SocketImpl        = net::WinSocket;
    using SocketServerImpl  = net::WinSocketServer;
#else
#   include "CurlHttpClient.hpp"
#   include "PosixSocket.hpp"
#   include <sys/socket.h>
#   include <netdb.h>
#   include <netinet/in.h>
#   include <arpa/inet.h>
    using HttpClientImpl    = net::CurlHttpClient;
    using SocketImpl        = net::PosixSocket;
    using SocketServerImpl  = net::PosixSocketServer;
#endif
