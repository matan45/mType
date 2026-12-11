// MYT-644: a receive that times out rejects with a TimeoutException. The
// server accepts and sends nothing; the client's 200 ms receive timeout
// runs out.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpServer server = new TcpServer();
server.onConnection(async conn -> {
    // Wait for the client to give up and close, then close too.
    conn.setTimeout(5000);
    try {
        String ignored = await conn.receiveAsync(16);
    } catch (Exception e) {
    }
    conn.close();
});
server.listen(0, "127.0.0.1");

TcpSocket client = new TcpSocket();
client.setTimeout(200);
try {
    await client.connectAsync("127.0.0.1", server.getPort());
    String reply = await client.receiveAsync(16);
    print("FAIL: received '" + reply.getValue() + "'");
} catch (TimeoutException e) {
    print("TimeoutException: " + e.getMessage());
}
client.close();
server.stop();
print("done");

// Expected output:
// TimeoutException: recv timed out
// done
