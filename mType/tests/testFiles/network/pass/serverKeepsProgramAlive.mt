// MYT-696: a listening server is work: the script has ended, and the program
// goes on until the handler stops the server.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

TcpServer server = new TcpServer();
server.onConnection(async conn -> {
    String data = await conn.receiveAsync(1024);
    print("server got " + data.getValue());
    conn.close();
    server.stop();
    print("server stopped");
});
server.listen(0, "127.0.0.1");

function async client(int port): Promise<void> {
    await delay(20);
    TcpSocket socket = new TcpSocket();
    socket.setTimeout(5000);
    await socket.connectAsync("127.0.0.1", port);
    await socket.sendAsync("hello");
    await delay(50);
    socket.close();
}

client(server.getPort());
print("script ends");
