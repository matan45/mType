// MYT-698: a promise rejected at once and awaited later in the same turn is
// handled: calls that wait and code between do not make it an unhandled one.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

function async broken(string text): Promise<Int> { throw new Exception(text); }
function async slow(): Promise<Int> { await delay(1); return 1; }

function async main(): Promise<void> {
    Promise<Int> rejected = broken("first");
    Promise<Int> waiting = slow();
    int sum = 0;
    for (int i = 0; i < 1000; i++) { sum = sum + i; }
    try { sum = sum + (await rejected).getValue(); } catch (Exception e) { print("caught " + e.getMessage()); }
    Promise<Int>[] many = [broken("second"), broken("third")];
    for (Promise<Int> one : many) {
        try { sum = sum + (await one).getValue(); } catch (Exception e) { print("caught " + e.getMessage()); }
    }
    print("sum " + (sum + (await waiting).getValue()));
}

await main();
print("end");
