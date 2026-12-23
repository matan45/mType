// MYT-731: a local variable type.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
function f(): void { Box<Pear>? b = null; }
print("unreachable");
