// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. A lambda written in a constructor is
// not the constructor.
import * from "../../lib/functional/Consumer.mt";
class Lam {
    public final int c;
    constructor() {
        Consumer<Lam> set = x -> { this.c = 1; };
        set.accept(this);
    }
}
Lam lam = new Lam();
