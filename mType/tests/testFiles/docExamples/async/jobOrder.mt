import * from "../../lib/primitives/Int.mt";

function async tick(): Promise<void> {
    await delay(5);
}

function async waiter(string name, Promise<void> signal): Promise<void> {
    await signal;
    print(name + " goes on");
}

Promise<void> signal = tick();
waiter("a", signal);
Promise<void> b = waiter("b", signal);
print("both wait");
await b;
print("top level goes on");
