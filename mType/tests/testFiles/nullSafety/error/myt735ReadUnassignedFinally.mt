// MYT-735: a variable is assigned before it is read.
import * from "../../lib/exceptions/Exception.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(): void {
    Apple a;
    try { throw new Exception("x"); } finally { print(a.grams); }
}
f();
