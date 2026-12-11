// MYT-614 (item 3): a functional interface called with the wrong number of
// arguments. Function.apply takes one; the call used to compile and fail at
// run time. Pinned to the compile-time message.
import * from "../../lib/functional/Function.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    Function<Int, Int> twice = x -> new Int(x.getValue() * 2);
    Int r = twice.apply(new Int(1), new Int(2));
    print(r.getValue());
}
main();
