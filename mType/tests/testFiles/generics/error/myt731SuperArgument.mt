// MYT-731: a type written in a super(...) argument.
interface Named { function name(): string; }
class Pear { }
class Fig implements Named { public function name(): string { return "fig"; } }

class Box<T extends Named> { }
class Base { public constructor(Object o) { } }
class Sub extends Base { public constructor() : super(new Box<Pear>()) { } }
print("unreachable");
