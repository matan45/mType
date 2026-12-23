// MYT-731: a nested type argument.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Wrap<T> { }
class Deep extends Wrap<Wrap<Box<Pear>[]>> { }
print("unreachable");
