// MYT-686: a server whose handler waits serves two clients at once: the second
// gets its answer while the handler of the first still waits for more.
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

class Trace { public static string text = ""; public static int open = 0; public static int most = 0; }

function async serve(TcpSocket conn): Promise<void> {
    Trace::open = Trace::open + 1;
    if (Trace::open > Trace::most) { Trace::most = Trace::open; }
    String name = await conn.receiveAsync(1024);
    await conn.sendAsync("hello " + name.getValue());
    String word = await conn.receiveAsync(1024);
    Trace::text = Trace::text + name.getValue() + ":" + word.getValue() + " ";
    await conn.sendAsync("bye " + name.getValue());
    conn.close();
    Trace::open = Trace::open - 1;
}

function async ask(TcpSocket socket, string text): Promise<String> {
    await socket.sendAsync(text);
    return await socket.receiveAsync(1024);
}

function async main(): Promise<void> {
    TcpServer server = new TcpServer();
    server.onConnection(async conn -> { await serve(conn); });
    server.listen(0, "127.0.0.1");
    TcpSocket one = new TcpSocket();
    TcpSocket two = new TcpSocket();
    one.setTimeout(5000);
    two.setTimeout(5000);
    await one.connectAsync("127.0.0.1", server.getPort());
    print((await ask(one, "one")).getValue());
    await two.connectAsync("127.0.0.1", server.getPort());
    print((await ask(two, "two")).getValue());
    print((await ask(two, "late")).getValue());
    print((await ask(one, "later")).getValue());
    one.close();
    two.close();
    server.stop();
    await delay(100);
    print(Trace::text + "most " + Trace::most + ", open " + Trace::open);
}

await main();
