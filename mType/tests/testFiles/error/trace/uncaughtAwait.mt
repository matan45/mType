// MYT-743: as uncaughtThrow, from a compiled async function through two awaits.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

function check(int n): int {
    if (n > 150) { throw new Exception("no item " + n); }
    return n;
}
function async load(int n): Promise<Int> { return new Int(check(n)); }
function async loadNext(int n): Promise<Int> {
    Int item = await load(n + 1);
    return item;
}
int total = 0;
for (int i = 0; i < 200; i++) {
    Int item = await loadNext(i);
    total = total + item.getValue();
}
print(total);
