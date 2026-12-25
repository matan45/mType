// MYT-614 (item 1): for-each over an interface-typed source that is null. The
// field is never set, which the compiler does not see, so the loop must fail
// at run time on the null source, never crash.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

class Holder {
    public List<Int> items;
    public constructor() { }
}

function main(): void {
    for (Int x : new Holder().items) {
        print(x.getValue());
    }
}

main();
