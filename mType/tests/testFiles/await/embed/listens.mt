// Run by C++ (LibraryTestSuite_EventLoop): a server and nothing else to do.
import * from "../../lib/net/TcpServer.mt";

class Listener {
    public static TcpServer server = new TcpServer();
    public static function close(): void { Listener::server.stop(); }
}

Listener::server.onConnection(async conn -> { conn.close(); });
Listener::server.listen(0, "127.0.0.1");
