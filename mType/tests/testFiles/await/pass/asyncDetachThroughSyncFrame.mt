// MYT-693 AC 5: async g calls plain h, h calls async f, and f waits: h gets the
// pending promise and goes on, and so does g.
import { Int } from "../../lib/primitives/Int.mt";

function async f(int n): Promise<Int> {
    print("f starts");
    await delay(2);
    print("f resumes");
    return n + 1;
}

function h(int n): Promise<Int> {
    int local = n * 2;
    Promise<Int> pending = f(local);
    print("h goes on with " + local);
    return pending;
}

function async g(int n): Promise<Int> {
    int mine = n + 100;
    Promise<Int> pending = h(n);
    print("g goes on with " + mine);
    Int got = await pending;
    print("g got " + got.getValue());
    return got.getValue() + mine;
}

Promise<Int> result = g(5);
print("script goes on");
print((await result).getValue());
