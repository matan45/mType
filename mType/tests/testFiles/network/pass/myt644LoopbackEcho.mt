// MYT-644: a real TCP round trip on the loopback interface. The server
// listens on port 0 of 127.0.0.1 (the system picks a free port; only this
// machine can reach it, so no firewall prompt) and getPort() says which
// port it got.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpServer server = new TcpServer();
server.onConnection(async conn -> {
    try {
        String data = await conn.receiveAsync(1024);
        Int sent = await conn.sendAsync("ECHO:" + data.getValue());
    } catch (Exception e) {
        print("server error: " + e.toString());
    }
    conn.close();
});
server.listen(0, "127.0.0.1");

int port = server.getPort();
if (port > 0) {
    print("listening on a picked port");
} else {
    print("FAIL: getPort() returned " + port);
}

TcpSocket client = new TcpSocket();
client.setTimeout(5000);
try {
    await client.connectAsync("127.0.0.1", port);
    Int sent = await client.sendAsync("hello");
    String reply = await client.receiveAsync(1024);
    print("reply: " + reply.getValue());
} catch (Exception e) {
    print("client error: " + e.toString());
}
client.close();
server.stop();
print("done");

// Expected output:
// listening on a picked port
// reply: ECHO:hello
// done
