// MYT-731: a field type.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Shelf { private Box<Pear>? b; }
print("unreachable");
