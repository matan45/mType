// MYT-731: an array where a class is asked for.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Shelf { private Box<Fig[]>? b; }
print("unreachable");
