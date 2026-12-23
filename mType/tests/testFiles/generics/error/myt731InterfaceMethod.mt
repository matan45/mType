// MYT-731: a return type in an interface.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
interface Maker { function make(): Box<Pear>?; }
print("unreachable");
