import * from "../../lib/primitives/String.mt";

function async load(string name, int ms): Promise<String> {
    await delay(ms);
    print("end " + name);
    return new String(name);
}

// One after the other: 60 ms
String first = await load("a", 40);
String second = await load("b", 20);
print(first.getValue() + second.getValue());

// At the same time: 40 ms
Promise<String> c = load("c", 40);
Promise<String> d = load("d", 20);
print((await c).getValue() + (await d).getValue());
