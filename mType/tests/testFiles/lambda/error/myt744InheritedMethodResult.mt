// MYT-744: own and inherited methods of an interface together have to be one.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
interface Fn<A, B> { function apply(A a): B; }
interface Length extends Fn<String, Int> { }
Length length = text -> text;
