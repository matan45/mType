---
title: Networking
sidebar_position: 7
---

# Networking

`lib/net/` provides HTTP and TCP primitives plus a JSON-over-HTTP convenience class. Most operations are async — use `await` to consume the resulting `Promise<T>`.

## HTTP — `Http` (static facade)

`Http` is a static facade with both sync and async variants. The sync methods wait with [`blockOn`](../language/async-await.md#blockon).

### Async

```mtype
import * from "lib/net/Http.mt";

function async main(): Promise<void> {
    HttpResponse resp = await Http::getAsync("https://api.example.com/users/42");
    if (resp.isOk()) {
        print(resp.body);
    }
}
```

| Method | Returns |
|---|---|
| `Http::getAsync(string url)` | `Promise<HttpResponse>` |
| `Http::postAsync(string url, string body)` | `Promise<HttpResponse>` |
| `Http::putAsync(string url, string body)` | `Promise<HttpResponse>` |
| `Http::deleteAsync(string url)` | `Promise<HttpResponse>` |

### Sync

The sync variants wait for the answer and return `HttpResponse` directly:

```mtype
HttpResponse resp = Http::get("https://api.example.com/users/42");
print(resp.status);
print(resp.body);
```

They hold up the code that calls them. Everything else, such as other `async` functions, timers and server callbacks, goes on meanwhile, in the middle of your function. Use the async variants in `async` code and at the top level of a script. An application that embeds mType may forbid the wait; then the sync variants throw an `IllegalStateException`.

| Method | Returns |
|---|---|
| `Http::get(string url)` | `HttpResponse` |
| `Http::post(string url, string body)` | `HttpResponse` |
| `Http::put(string url, string body)` | `HttpResponse` |
| `Http::delete(string url)` | `HttpResponse` |

### Builder Entry Point

For finer control over headers, method, and timeout, build an `HttpRequest`:

```mtype
HttpRequest req = Http::request("GET", "https://api.example.com/data");
// configure req (headers, timeout, etc.) then send
```

### `HttpResponse`

`HttpResponse` exposes:

- `int status` — HTTP status code
- `string body` — response body
- `isOk(): bool` — true for 2xx
- (plus headers via the standard accessor methods on the type)

## JSON-over-HTTP — `JsonApi` (instance class)

`JsonApi` is a stateful HTTP client wrapper that defaults `Accept: application/json` and offers fluent header / timeout configuration. **Construct one per base URL** — its methods are instance methods.

```mtype
import * from "lib/net/JsonApi.mt";

function async main(): Promise<void> {
    JsonApi api = new JsonApi("https://api.example.com");
    api.setHeader("Authorization", "Bearer abc123");
    api.setTimeout(10000);

    String body = await api.get("/users/42");
    print(body.getValue());
}
```

### Methods

| Method | Returns |
|---|---|
| `setHeader(string name, string value)` | `JsonApi` (fluent) |
| `setTimeout(int ms)` | `JsonApi` (fluent) |
| `async get(string path)` | `Promise<String>` (raw body) |
| `async post(string path, string jsonBody)` | `Promise<String>` |
| `async put(string path, string jsonBody)` | `Promise<String>` |
| `async delete(string path)` | `Promise<String>` |
| `async getAs<T>(string path, string className)` | `Promise<T>` (deserialized) |
| `async postAs<T>(string path, T obj, string className)` | `Promise<T>` |

Non-2xx responses raise `HttpException` carrying the status code.

### Typed GET / POST

`getAs<T>` and `postAs<T>` combine HTTP with JSON deserialization in one call:

```mtype
JsonApi api = new JsonApi("https://api.example.com");
User u = await api.getAs<User>("/users/42", "User");
print(u.name);
```

`postAs` serializes the request body, sends it, and deserializes the response — useful for typed CRUD APIs.

## TCP

```mtype fixture=net/echo.mt
import * from "lib/net/TcpServer.mt";
import * from "lib/net/TcpSocket.mt";

TcpServer server = new TcpServer();
server.onConnection(async client -> {
    String data = await client.receiveAsync(1024);
    await client.sendAsync("echo: " + data.getValue());
    client.close();
});
server.listen(0, "127.0.0.1");                 // 0: a free port

function async ask(string text): Promise<void> {
    TcpSocket socket = new TcpSocket();
    await socket.connectAsync("127.0.0.1", server.getPort());
    await socket.sendAsync(text);
    String answer = await socket.receiveAsync(1024);
    print(answer.getValue());
    socket.close();
}

await ask("one");
await ask("two");
server.stop();                                 // a listening server keeps the program running
```

```text
echo: one
echo: two
```

- The callback of `onConnection` runs for each client. At its first wait the next client gets its turn, so clients are served side by side. Callbacks that share data have to [look at it again after each wait](../language/async-await.md#shared-state).
- A server that listens keeps the program running. It ends after `stop()`, once its other work is done.
- An exception that leaves a callback is an [unhandled rejection](../language/async-await.md#unhandled-rejections): it ends the program. Catch it in the callback, so that one client cannot end the server.

For a larger TCP sample, see `examples/chat-room/`, which starts a callback-based chat server and scripted clients.

## Exceptions

`lib/net/exceptions/` defines:

- `NetworkException`
- `ConnectionException`
- `DnsException`
- `HttpException` (carries `status`)
- `TimeoutException`

See [Exceptions](exceptions.md) for catching patterns.

## See Also

- [Async / Await](../language/async-await.md)
- [JSON](json.md) — `Json` is what `JsonApi.getAs<T>` uses under the hood.
