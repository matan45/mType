import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// The parameter says what the lambda returns.
interface Fn<A, B> { function ap(A a): B; }
interface Reader { function read(string s): string; }
interface Later { function get(int n): Promise<Int>; }

function use(Reader r): string { return r.read("a"); }
print(use(x -> 5));
