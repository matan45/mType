// MYT-731: a constructor parameter type.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Shelf { public constructor(Box<Pear>[] row) { } }
print("unreachable");
