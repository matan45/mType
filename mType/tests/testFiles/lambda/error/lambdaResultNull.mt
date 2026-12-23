import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// A string is never null.
interface Fn<A, B> { function ap(A a): B; }
interface Reader { function read(string s): string; }
interface Later { function get(int n): Promise<Int>; }

Reader r = x -> null;
print(r.read("a"));
