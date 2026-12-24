// MYT-744: explicit type arguments are checked with several overloads too. The
// call went to the overload declared last, without a check.
import * from "../../lib/primitives/Int.mt";
class Box<T> { public constructor() { } }
function show(Box<Int> box): void { }
function <T> show(Box<T> box): void { }

show<Box<Int>>(new Box<Int>());
