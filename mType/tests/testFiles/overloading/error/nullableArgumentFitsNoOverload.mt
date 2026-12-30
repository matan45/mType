// ERROR: the types fit, but no overload takes null.
class A { public constructor() { } }
class P extends A { public constructor() : super() { } }
function f(A x): string { return "A"; }
function f(P x): string { return "P"; }
A? a = null;
print(f(a));
