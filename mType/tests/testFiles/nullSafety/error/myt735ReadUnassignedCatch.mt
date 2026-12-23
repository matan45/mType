// MYT-735: a variable is assigned before it is read.
import * from "../../lib/exceptions/Exception.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(): int {
    Apple a;
    try { a = new Apple(1); } catch (Exception e) { print("caught"); }
    return a.grams;
}
print(f());
