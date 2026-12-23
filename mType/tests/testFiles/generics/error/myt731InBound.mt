// MYT-731: a type written in a bound.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Shelf<S extends Box<Pear>> { }
print("unreachable");
