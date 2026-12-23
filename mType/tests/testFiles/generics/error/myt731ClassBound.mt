// MYT-731: a class as the bound.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Crate<T extends Fig> { }
class Figlet extends Fig { }
Crate<Figlet> ok = new Crate<Figlet>();
Crate<Named> c = new Crate<Named>();
print("unreachable");
