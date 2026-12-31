// MYT-685, MYT-692: a finally block waits while an exception is on its way out.
// The exception belongs to the call: it goes on after the block, and code that
// runs meanwhile (also a try statement, also one with an exception of its own)
// does not see it.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async failing(string name): Promise<Int> {
    try {
        throw new IllegalStateException("of " + name);
    } finally {
        print(name + " finally");
        await delay(2);
        print(name + " finally ends");
    }
}

function quiet(): int {
    int n = 0;
    try { n = 1; } finally { n = n + 10; }
    try { throw new Exception("own"); } catch (Exception e) { n = n + 100; } finally { n = n + 1000; }
    return n;
}

function async report(string name, Promise<Int> call): Promise<void> {
    try {
        Int value = await call;
        print(name + " lost its exception, " + value.getValue());
    } catch (IllegalStateException e) {
        print(name + " caught " + e.getMessage());
    }
}

function async main(): Promise<void> {
    Promise<void> a = report("a", failing("a"));
    print("while a waits: " + quiet());
    Promise<void> b = report("b", failing("b"));
    print("while both wait: " + quiet());
    await b;
    await a;
    print("after: " + quiet());
}

main();
