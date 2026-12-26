// Functional interface for async callbacks. Used by TcpServer.onConnection
// and TcpServer.onError so handler bodies can `await` other async operations.
//
// Usage:
//   AsyncConsumer<TcpSocket> handler = async conn -> {
//       String data = await conn.receiveAsync(1024);
//       await conn.sendAsync("ECHO:" + data.getValue());
//       conn.close();
//   };
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::asyncConsumer). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   interface: AsyncConsumer   type parameter: T   methods: accept/1
interface AsyncConsumer<T> {
    function async accept(T t): Promise<void>;
}
