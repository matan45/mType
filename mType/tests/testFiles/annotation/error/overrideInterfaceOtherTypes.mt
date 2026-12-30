// ERROR: the interface has f(string), not f(int).
interface F { function f(string x): string; }
class C implements F {
    public constructor() { }
    public function f(string x): string { return "string"; }
    @Override public function f(int x): string { return "int"; }
}
print(new C().f(1));
