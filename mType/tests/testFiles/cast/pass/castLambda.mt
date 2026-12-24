// MYT-744: a cast names the interface of a lambda, and a value whose type is
// that interface already keeps it. Both failed when they ran: a lambda does not
// know its interface.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

interface Num { function run(int n): int; }
interface Other { function other(int n): int; }
interface Show { function show(int n): string; }
interface Fn<T> { function apply(T v): T; }
interface Loader { function load(int n): Promise<Int>; }

function go(Num f): string { return "num " + f.run(1); }
function go(Other f): string { return "other " + f.other(1); }
function <T> same(): Fn<T> { return (Fn<T>) (v -> v); }
function <T> again(Fn<T> f, T v): T { Fn<T> g = (Fn<T>) f; return g.apply(v); }
class Plus implements Num { public constructor() { } public function run(int n): int { return n + 1; } }

Num num = (Num) (n -> n + 1);
print(num.run(1) + " " + ((Num) (n -> { return n * 2; })).run(4));
print(go((Num) (n -> n)) + ", " + go((Other) (n -> n + 1)));
print(((Show) (n -> "n = " + n)).show(3));
print(((Fn<Int>) (v -> new Int(v.value + 1))).apply(new Int(1)) + " " + same<Int>().apply(new Int(5)) + " "
    + again<Int>(v -> new Int(v.value * 3), new Int(5)));

Num kept = (Num) num;
Object any = (Object) num;
Object lambda = (Object) (n -> n);
print(kept.run(5) + " " + (any == null) + " " + (lambda == null));
Num? maybe = num;
if (maybe != null) { Num sure = (Num) maybe; print(sure.run(6)); }

// A cast that has something to check still checks.
Num plus = new Plus();
Plus down = (Plus) plus;
Object object = plus;
print(down.run(1) + " " + ((Num) object).run(2));
try { Plus wrong = (Plus) num; print("no"); } catch (ClassCastException e) { print("refused"); }

function async main(): Promise<void> { print(await ((Loader) (async n -> new Int(n))).load(7)); }
main();
