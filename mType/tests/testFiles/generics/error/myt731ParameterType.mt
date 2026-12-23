// MYT-731: a parameter type.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
function open(Box<Pear> b): void { }
print("unreachable");
