// MYT-612: a call to a void function or method has no value; using one where
// a value is needed is a compile error (it compiled and produced null).
class Holder { public int v; public constructor() { this.v = 0; } }
function quiet(): void { }

Holder h = new Holder();
h.v = quiet();
print(h.v);
