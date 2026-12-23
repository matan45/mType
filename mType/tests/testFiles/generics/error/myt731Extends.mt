// MYT-731: an extends clause.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class PearBox extends Box<Pear> { }
print("unreachable");
