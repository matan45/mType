// MYT-698: a promise rejected at once, awaited only after a wait: when the
// program began to wait nobody had asked for it, and that is what is reported.
// (The same as in Node.js.)
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

function async broken(): Promise<Int> { throw new Exception("asked for too late"); }

function async main(): Promise<void> {
    Promise<Int> call = broken();
    await delay(5);
    try { await call; } catch (Exception e) { print("caught " + e.getMessage()); }
}

await main();
