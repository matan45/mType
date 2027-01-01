import * from "AsyncConsumer.mt";
import * from "TcpSocket.mt";
import * from "exceptions/NetworkException.mt";

// TCP listening server. listen() spawns a worker accept thread in C++; for
// each accepted client the worker posts back to the VM event loop, which runs
// the stored onConnection consumer. The callback is async, so its body can
// `await` socket I/O; at its first wait the next client gets its turn. An
// exception that leaves it ends the program. A server that listens keeps the
// program running: always call stop().
class TcpServer {
    public int handle;

    public constructor() {
        this.handle = __net_tcpserver_create();
    }

    // Port 0 lets the system pick a free port; getPort() tells which.
    // Throws ConnectionException when the port cannot be bound.
    public function listen(int port): void {
        __net_tcpserver_listen(this.handle, port);
    }

    // MYT-644: listens on one IPv4 address only, e.g. "127.0.0.1" for a
    // server only this machine can reach.
    public function listen(int port, string host): void {
        __net_tcpserver_listenOn(this.handle, host, port);
    }

    // MYT-644: the port the server listens on (0 before listen()).
    public function getPort(): int {
        return __net_tcpserver_port(this.handle);
    }

    public function onConnection(AsyncConsumer<TcpSocket> callback): void {
        __net_tcpserver_onConnection(this.handle, callback);
    }

    public function onError(AsyncConsumer<NetworkException> callback): void {
        __net_tcpserver_onError(this.handle, callback);
    }

    public function stop(): void {
        __net_tcpserver_stop(this.handle);
    }
}
