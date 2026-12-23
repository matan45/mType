import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// read returns a string, so a return needs a value.
interface Fn<A, B> { function ap(A a): B; }
interface Reader { function read(string s): string; }
interface Later { function get(int n): Promise<Int>; }

Reader r = x -> { return; };
print(r.read("a"));
