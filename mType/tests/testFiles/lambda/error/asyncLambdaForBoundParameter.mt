// MYT-744: The same through a type argument.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Source<T> { function get(): T; }
Source<String> source = async () -> new String("s");
