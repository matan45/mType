// MYT-750: the server hands a connection to accept(TcpSocket) of the
// AsyncConsumer, also when its class has another accept beside it.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/net/AsyncConsumer.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

class Greeter implements AsyncConsumer<TcpSocket> {
    public constructor() { }
    public function async accept(string name): Promise<void> { print("accept(string)"); }
    public function async accept(TcpSocket connection): Promise<void> {
        String name = await connection.receiveAsync(1024);
        Int sent = await connection.sendAsync("hello " + name.getValue());
        connection.close();
    }
    public function async accept(Int number): Promise<void> { print("accept(Int)"); }
}

TcpServer server = new TcpServer();
server.onConnection(new Greeter());
server.listen(0, "127.0.0.1");

TcpSocket client = new TcpSocket();
client.setTimeout(5000);
await client.connectAsync("127.0.0.1", server.getPort());
Int sent = await client.sendAsync("apple");
String reply = await client.receiveAsync(1024);
print(reply.getValue());
client.close();
server.stop();
