import * from "../../lib/primitives/String.mt";

function async load(string name): Promise<String> {
    print("start " + name);
    await delay(20);
    print("end " + name);
    return new String(name);
}

print("before");
Promise<String> a = load("a");      // runs up to its await, then gives a promise
print("after");
print("got " + (await a).getValue());
