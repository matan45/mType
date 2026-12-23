// MYT-731: a new expression.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
Object b = new Box<Pear>();
print("unreachable");
