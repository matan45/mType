import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// B is String here, so an Int is no result.
interface Fn<A, B> { function ap(A a): B; }
interface Reader { function read(string s): string; }
interface Later { function get(int n): Promise<Int>; }

Fn<Int, String> f = a -> a;
print(f.ap(new Int(1)));
