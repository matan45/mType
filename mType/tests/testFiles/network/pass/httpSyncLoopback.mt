// MYT-699: the calls of Http, HttpRequest and TcpSocket that wait. The script
// serves its own requests: the handler of the server runs while the call that
// waits for the answer blocks.
import * from "../../lib/net/Http.mt";
import * from "../../lib/net/TcpServer.mt";
import * from "../../lib/exceptions/Exception.mt";

TcpServer server = new TcpServer();
server.onConnection(async client -> {
    String request = await client.receiveAsync(4096);
    string line = substring(request.getValue(), 0, indexOf(request.getValue(), "\r\n"));
    string body = "you sent " + line;
    await client.sendAsync("HTTP/1.1 200 OK\r\nContent-Length: " + strLength(body) + "\r\nConnection: close\r\n\r\n" + body);
    client.close();
});
server.listen(0, "127.0.0.1");
string url = "http://127.0.0.1:" + server.getPort();

function fetch(string path): string {
    HttpResponse r = Http::get(url + path);
    return r.status + " " + r.body;
}

print(fetch("/a"));
HttpResponse posted = Http::post(url + "/b", "x");
print(posted.body);
print(Http::put(url + "/c", "x").body);
print(Http::delete(url + "/d").body);
print(Http::request("GET", url + "/e").send().body);

TcpSocket s = new TcpSocket();
s.connect("127.0.0.1", server.getPort());
s.send("raw\r\n\r\n");
print(strLength(s.receive(4096)) > 20);
s.close();
server.stop();
