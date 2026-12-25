// ERROR: a call on a `T extends F` is checked against F's method.
interface F { function f(string x): string; }
class C implements F { public constructor() { } public function f(string x): string { return x; } }
function <T extends F> g(T x): string { return x.f(3); }
print(g<C>(new C()));
