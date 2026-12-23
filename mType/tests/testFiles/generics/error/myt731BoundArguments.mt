// MYT-731: a bound met with another type argument.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

interface Ranked<T> { function rank(T other): int; }
class Num implements Ranked<Fig> { public function rank(Fig other): int { return 0; } }
class Sorted<T extends Ranked<T>> { }
Sorted<Num> s = new Sorted<Num>();
print("unreachable");
