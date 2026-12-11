// MYT-644: network rejections classified by a function the JIT has
// compiled (it is hot after 100 calls with an exception the script built).
// Each network exception is a ConnectionException built on the VM thread (an
// instance from the pool, fields set by hand), so `isClassOf` and field reads
// in compiled code must see a normal object.
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/exceptions/Exception.mt";

function kindOf(Exception e): string {
    if (e isClassOf TimeoutException) {
        return "timeout";
    }
    if (e isClassOf ConnectionException) {
        return "connection";
    }
    return "other";
}

Exception local = new ConnectionException("built by the script");
int warm = 0;
for (int i = 0; i < 150; i++) {
    if (kindOf(local) == "connection") {
        warm++;
    }
}

TcpSocket idle = new TcpSocket();
int connection = 0;
int other = 0;
string lastMessage = "";

for (int i = 0; i < 20; i++) {
    try {
        await idle.sendAsync("x");
    } catch (NetworkException e) {
        if (kindOf(e) == "connection") {
            connection++;
        } else {
            other++;
        }
        lastMessage = e.getMessage();
    }
}

idle.close();
print("warm-up: " + warm);
print("connection: " + connection);
print("other: " + other);
print("last message: " + lastMessage);

// Expected output:
// warm-up: 150
// connection: 20
// other: 0
// last message: socket not connected
