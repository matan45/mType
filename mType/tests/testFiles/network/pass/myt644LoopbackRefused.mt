// MYT-644: the ticket's repro. Nothing listens on the port (a server picks
// a free one, then stops), so connectAsync is refused, and the script
// catches the rejection as a ConnectionException. The class name is printed,
// not the message: it carries the platform's error code.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpServer probe = new TcpServer();
probe.listen(0, "127.0.0.1");
int port = probe.getPort();
probe.stop();

TcpSocket nobody = new TcpSocket();
nobody.setTimeout(2000);
try {
    await nobody.connectAsync("127.0.0.1", port);
    print("FAIL: connected");
} catch (ConnectionException e) {
    print("refused: caught as ConnectionException");
}
nobody.close();
print("done");

// Expected output:
// refused: caught as ConnectionException
// done
