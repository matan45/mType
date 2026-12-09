// MYT-644: a rejected network promise is an exception a script can catch,
// by its own class (ConnectionException), by NetworkException or by
// Exception. It used to surface as an uncatchable "User exception thrown:
// RuntimeException". A socket that never connected rejects sendAsync and
// receiveAsync at once ("connection:socket not connected"), so no listener
// and no network are needed.
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpSocket idle = new TcpSocket();

try {
    await idle.sendAsync("ping");
    print("FAIL: sendAsync resolved");
} catch (ConnectionException e) {
    print("ConnectionException: " + e.getMessage());
}

try {
    await idle.receiveAsync(16);
    print("FAIL: receiveAsync resolved");
} catch (NetworkException e) {
    print("NetworkException: " + e.toString());
}

// The sync wrapper awaits inside an async method of TcpSocket.
try {
    idle.send("sync");
    print("FAIL: send returned");
} catch (Exception e) {
    print("Exception: " + e.getMessage());
}

// From inside an async function of the script.
function async trySend(TcpSocket socket): Promise<void> {
    try {
        await socket.sendAsync("from async");
        print("FAIL: sendAsync resolved in async function");
    } catch (ConnectionException e) {
        print("in async function: " + e.toString());
    }
}

await trySend(idle);
idle.close();
print("done");

// Expected output:
// ConnectionException: socket not connected
// NetworkException: ConnectionException: socket not connected
// Exception: socket not connected
// in async function: ConnectionException: socket not connected
// done
