// MYT-693 AC 4: try, catch and finally around waits: the caller goes on when
// the function first waits; the blocks run in their order, each once.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

function async guarded(string name, bool fails): Promise<Int> {
    try {
        print(name + " try");
        await delay(1);
        if (fails) { await delayReject(1, new Exception(name + " rejected")); }
        print(name + " try ends");
        return 1;
    } catch (Exception e) {
        print(name + " catch " + e.getMessage());
        await delay(1);
        print(name + " catch ends");
        return 2;
    } finally {
        print(name + " finally");
        await delay(1);
        print(name + " finally ends");
    }
}

function async main(): Promise<void> {
    Promise<Int> good = guarded("good", false);
    print("main goes on");
    print("good gave " + (await good).getValue());
    Promise<Int> bad = guarded("bad", true);
    print("main goes on");
    print("bad gave " + (await bad).getValue());
}

main();
print("script goes on");
