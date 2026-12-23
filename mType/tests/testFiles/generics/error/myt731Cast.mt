// MYT-731: a cast.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
function f(Object o): Object { return (Box<Pear>) o; }
print("unreachable");
