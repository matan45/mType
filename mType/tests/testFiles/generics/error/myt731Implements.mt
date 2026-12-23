// MYT-731: an implements clause.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

interface Sink<T extends Named> { function take(T x): void; }
class Eater implements Sink<Pear> { public function take(Pear x): void { } }
print("unreachable");
