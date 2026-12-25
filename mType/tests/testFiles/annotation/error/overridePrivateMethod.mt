// ERROR: a private method, as one without a modifier is, is not inherited.
class Base { function f(int n): string { return "Base"; } }
class Kid extends Base {
    @Override public function f(int n): string { return "Kid"; }
}
