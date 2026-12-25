// Edge: for-each over a nullable collection is refused: it needs a null check
// first (MYT-749; it used to fail on the null when it ran).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    ArrayList<Int>? maybe = null;
    for (Int x : maybe) {
        print(x.getValue());
    }
}

main();
