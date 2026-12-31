// Loopback integration test for TcpServer + TcpSocket. Brings up a server on
// a free port of 127.0.0.1, has a client connect and exchange one message, then
// shuts the server down. Exercises async/await, lambdas, native callback
// marshalling, and the resource-cleanup path.
//
// Requires MYT-113 (mtest async test support) to run under runNetworkTests.mt.
import * from "../../lib/mtest/Mtest.mt";
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/net/TcpSocket.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

public class TcpEchoTest extends TestSuite {
    public constructor() : super() { }

    private function async handleEchoClient(TcpSocket conn): Promise<void> {
        try {
            String data = await conn.receiveAsync(1024);
            Int sent = await conn.sendAsync("HELPER:" + data.getValue());
        } catch (Exception e) {
            print("server helper error: " + e.getMessage());
        }
        conn.close();
    }

    @Test
    public function async testEchoLoopback(): Promise<void> {
        TcpServer srv = new TcpServer();
        srv.onConnection(async conn -> {
            try {
                String data = await conn.receiveAsync(1024);
                Int sent = await conn.sendAsync("ECHO:" + data.getValue());
            } catch (Exception e) {
                print("server error: " + e.getMessage());
            }
            conn.close();
        });
        srv.listen(0, "127.0.0.1");
        int port = srv.getPort();

        TcpSocket client = new TcpSocket();
        client.setTimeout(2000);
        try {
            await client.connectAsync("127.0.0.1", port);
            Int sent = await client.sendAsync("hello");
            String reply = await client.receiveAsync(1024);
            assertEqual(reply.getValue(), "ECHO:hello");
        } catch (Exception e) {
            client.close();
            srv.stop();
            throw e;
        }
        client.close();
        srv.stop();
    }

    @Test
    public function async testServerStopUnblocks(): Promise<void> {
        TcpServer srv = new TcpServer();
        srv.listen(0, "127.0.0.1");
        srv.stop();
        // Successfully reaching here means stop() joined the accept thread.
        assertTrue(true);
    }

    @Test
    public function async testOnConnectionLambdaParameterCanBeForwarded(): Promise<void> {
        TcpServer srv = new TcpServer();
        srv.onConnection(async conn -> {
            await this.handleEchoClient(conn);
        });
        srv.listen(0, "127.0.0.1");
        int port = srv.getPort();

        TcpSocket client = new TcpSocket();
        client.setTimeout(2000);
        try {
            await client.connectAsync("127.0.0.1", port);
            Int sent = await client.sendAsync("typed");
            String reply = await client.receiveAsync(1024);
            assertEqual(reply.getValue(), "HELPER:typed");
        } catch (Exception e) {
            client.close();
            srv.stop();
            throw e;
        }
        client.close();
        srv.stop();
    }
}
