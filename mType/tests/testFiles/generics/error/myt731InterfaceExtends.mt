// MYT-731: an interface's extends clause.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

interface Sink<T extends Named> { function take(T x): void; }
interface PearSink extends Sink<Pear> { }
print("unreachable");
