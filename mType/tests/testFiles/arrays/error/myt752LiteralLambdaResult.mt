// MYT-752 (3): the lambdas of an array literal are checked against the type
// arguments of the element type.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Fn<A, B> { function apply(A a): B; }

Fn<Int, String>[] names = [x -> x];
