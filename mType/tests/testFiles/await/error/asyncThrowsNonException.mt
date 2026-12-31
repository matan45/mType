// MYT-687: an async function throws an object that is no Exception: the error
// is one of the compiler, not a rejection.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Plain {
    public string text;
    public constructor(string text) { this.text = text; }
}

function async broken(): Promise<Int> {
    throw new Plain("no exception");
}

function async main(): Promise<void> {
    try { await broken(); } catch (Exception e) { print("caught"); }
}

await main();
