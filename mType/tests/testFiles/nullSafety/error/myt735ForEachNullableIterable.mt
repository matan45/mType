// MYT-735: nullable elements need a nullable loop variable.
import * from "../../lib/Iterable.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function sum(Iterable<Apple?> apples): int {
    int n = 0;
    for (Apple a : apples) { n = n + a.grams; }
    return n;
}
print("compiled");
