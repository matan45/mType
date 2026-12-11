// MYT-614 (item 1): for-each over a nullable interface-typed source that is
// null. It compiles, as the class-typed twin forEachNullCollection.mt does,
// and must fail at run time on the null source, never crash.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<Int>? maybe = null;
    for (Int x : maybe) {
        print(x.getValue());
    }
}

main();
