// MYT-750: each overload has a bound that the call breaks: no candidate is left.
import * from "../../lib/primitives/Int.mt";

class Animal { public constructor() { } }
interface Named { function label(): string; }
function <T extends Animal> f(T a, int b): string { return "animal"; }
function <T extends Named> f(T a, float b): string { return "named"; }
print(f(1, 2));
