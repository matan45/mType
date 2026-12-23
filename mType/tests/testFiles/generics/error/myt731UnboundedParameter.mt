// MYT-731: a type parameter without the bound.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Open<U> extends Box<U> { }
print("unreachable");
