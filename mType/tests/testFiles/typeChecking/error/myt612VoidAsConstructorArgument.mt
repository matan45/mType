// MYT-612: a call to a void function or method has no value; using one where
// a value is needed is a compile error (it compiled and produced null).
class Box { public int value; public constructor(int v) { this.value = v; } }
function quiet(): void { }

Box b = new Box(quiet());
print(b.value);
