// MYT-644: a server that cannot listen throws an exception the script can
// catch (listen() used to end the script with a native error). A bad bind
// address is a ConnectionException; listening twice is a NetworkException.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpServer server = new TcpServer();
try {
    server.listen(0, "not-an-address");
    print("FAIL: listened on a bad address");
} catch (ConnectionException e) {
    print("bad address: " + e.getMessage());
}

server.listen(0, "127.0.0.1");
try {
    server.listen(0, "127.0.0.1");
    print("FAIL: listened twice");
} catch (NetworkException e) {
    print("twice: " + e.toString());
}
server.stop();
print("done");

// Expected output:
// bad address: invalid bind address 'not-an-address'
// twice: NetworkException: server already listening
// done
