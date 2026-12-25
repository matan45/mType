// MYT-751: the only constructor of the parent is its own.
class Base { private constructor() { print("B"); } }
class Kid extends Base { public constructor() : super() { } }
new Kid();
