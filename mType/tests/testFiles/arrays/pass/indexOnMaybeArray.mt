// Object and a type parameter may stand for an array: the run time decides.
import { Int } from "../../lib/primitives/Int.mt";

function <T> first(T t): Object { return t[0]; }
Object o = new Int[2];
o[0] = new Int(4);
print(o[0]);
print(first<Int[]>([new Int(7)]));
