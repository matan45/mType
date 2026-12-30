// MYT-644: an uncaught network rejection reports its class and message (it
// used to read "Error at <unknown>:1:1: User exception thrown:
// RuntimeException"), located where the library's await raised it (MYT-743).
import * from "../../lib/net/TcpSocket.mt";

TcpSocket idle = new TcpSocket();
await idle.sendAsync("ping");
print("not reached");
