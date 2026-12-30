// One symbol under several names in one list: every name works, and the names
// mean the same class or function.
import { Box, Box as Crate, Box as Chest, twice as dbl, twice as two } from "shapes.mt";
import * from "../../../lib/primitives/String.mt";

class Shelf {
    public Crate<String> left;
    public Chest<String> right;
    public constructor(Chest<String> both) { this.left = both; this.right = both; }
}

function main(): void {
    Crate<String> crate = new Crate<String>(new String("c"));
    Chest<String> chest = crate;
    Box<String> box = new Chest<String>(new String("b"));
    Object any = box;
    print(crate == chest);
    print(any isClassOf Crate);
    print(any isClassOf Chest);
    print(new Shelf(chest).left.item);
    print(((Crate<String>) any).item);
    print(Crate::count() + Chest::count());
    print(dbl(4));
    print(two("ab"));
}
main();
