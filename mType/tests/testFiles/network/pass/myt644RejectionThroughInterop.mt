// MYT-644: an async method reached through Method.invoke awaits a network
// promise that rejects. The rejection crosses the interop async driver
// (VirtualMachine::driveAsyncInvocation) and still reaches the script as a
// ConnectionException it can catch.
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Sender {
    public TcpSocket socket;

    public constructor() {
        socket = new TcpSocket();
    }

    public function async sendOnce(): Promise<void> {
        await socket.sendAsync("ping");
        print("FAIL: sendAsync resolved");
    }
}

Sender sender = new Sender();
Method send = Class::forName("Sender").getDeclaredMethod("sendOnce", 0);
Object[] noArgs = new Object[0];

try {
    await send.invoke(sender, noArgs);
    print("FAIL: no exception propagated");
} catch (ConnectionException e) {
    print("through Method.invoke: " + e.toString());
}

sender.socket.close();
print("done");

// Expected output:
// through Method.invoke: ConnectionException: socket not connected
// done
