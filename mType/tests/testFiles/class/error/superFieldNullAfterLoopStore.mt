class Part { public function m(): void { } }
class Base { protected Part? part = new Part(); }
class Derived extends Base {
    public function f(): void {
        if (part != null) {
            for (int i = 0; i < 2; i++) {
                part.m();
                super.part = null;
            }
        }
    }
}
new Derived().f();
