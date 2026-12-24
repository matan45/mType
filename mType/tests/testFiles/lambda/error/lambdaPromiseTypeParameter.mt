// MYT-744: The type parameter of the interface is bound to a Promise.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Source<T> { function get(): T; }
Source<Promise<Int>> source = () -> new Int(1);
