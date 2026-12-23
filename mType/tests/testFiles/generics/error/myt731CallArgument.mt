// MYT-731: a type written as a call's type argument.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
function <T> same(T x): T { return x; }
Object o = same<Box<Pear>>(new Box<Pear>());
print("unreachable");
