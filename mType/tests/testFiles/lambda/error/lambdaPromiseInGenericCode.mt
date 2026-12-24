// MYT-744: Which Promise is not known here, that it is one is.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Fetch<T> { function of(T value): Promise<T>; }
function <V> use(V value): void { Fetch<V> fetch = v -> v; }
