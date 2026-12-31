// MYT-687, MYT-692: of two calls that overlap one fails; the top level that
// awaits it reports it with its own message and place.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async load(int id): Promise<Int> {
    await delay(id);
    if (id == 2) { throw new IllegalStateException("no item " + id); }
    print("item " + id);
    return id;
}

Promise<Int> good = load(1);
Promise<Int> bad = load(2);
print("both wait");
Int first = await good;
Int second = await bad;
print("never " + first.getValue() + second.getValue());
