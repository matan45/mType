import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// An async lambda returns what its Promise holds.
interface Fn<A, B> { function ap(A a): B; }
interface Reader { function read(string s): string; }
interface Later { function get(int n): Promise<Int>; }

Later l = async n -> "s";
l.get(1);
