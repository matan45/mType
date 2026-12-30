// MYT-753: a cast in front of a lambda needs no parentheses, as in Java; async
// goes in front of a lambda with or without them.
import { Int } from "../../lib/primitives/Int.mt";
interface Num { function f(int n): int; }
interface ANum { function f(int n): Promise<Int>; }
Object a = (Num) n -> n + 1;
Object b = (Num) (n) -> n * 2;
Object c = (Num) (n -> n - 1);
print("" + ((Num) a).f(4) + ((Num) b).f(4) + ((Num) c).f(4) + ((Num) n -> n * 3).f(4));
ANum d = (ANum) async n -> new Int(n + 1);
ANum e = (ANum) async (n -> new Int(n + 2));
ANum f = (ANum) async (n) -> { return new Int(n + 3); };
ANum g = async (n -> new Int(n + 4));
ANum h = (ANum) (async n -> new Int(n + 5));
print("" + await d.f(1) + await e.f(1) + await f.f(1) + await g.f(1) + await h.f(1));
