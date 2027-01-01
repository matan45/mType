import * from "../../lib/exceptions/RuntimeException.mt";

function async load(string name, int ms): Promise<void> {
    await delay(ms);
    throw new RuntimeException("cannot load " + name);
}

// Catches its own error, so nothing is left unhandled.
function async tryLoad(string name, int ms): Promise<void> {
    try {
        await load(name, ms);
    } catch (RuntimeException e) {
        print(e.getMessage());
    }
}

Promise<void> a = tryLoad("a", 20);
Promise<void> b = tryLoad("b", 5);          // fails while the script still waits for a
await a;
await b;
print("done");
