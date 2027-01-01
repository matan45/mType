import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";

TcpServer server = new TcpServer();
server.onConnection(async client -> {
    String data = await client.receiveAsync(1024);
    await client.sendAsync("echo: " + data.getValue());
    client.close();
});
server.listen(0, "127.0.0.1");                 // 0: a free port

function async ask(string text): Promise<void> {
    TcpSocket socket = new TcpSocket();
    await socket.connectAsync("127.0.0.1", server.getPort());
    await socket.sendAsync(text);
    String answer = await socket.receiveAsync(1024);
    print(answer.getValue());
    socket.close();
}

await ask("one");
await ask("two");
server.stop();                                 // a listening server keeps the program running
