// MYT-686, MYT-698: a connection handler fails after it has waited. Its promise
// is dropped by the server, so the failure is one nobody handled; it was lost.
// It ends the program at once, while the client still waits.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async main(): Promise<void> {
    TcpServer server = new TcpServer();
    server.onConnection(async conn -> {
        String data = await conn.receiveAsync(1024);
        conn.close();
        throw new IllegalStateException("handler of " + data.getValue());
    });
    server.listen(0, "127.0.0.1");
    TcpSocket client = new TcpSocket();
    client.setTimeout(5000);
    await client.connectAsync("127.0.0.1", server.getPort());
    await client.sendAsync("hello");
    await delay(100);
    client.close();
    server.stop();
    print("never");
}

await main();
