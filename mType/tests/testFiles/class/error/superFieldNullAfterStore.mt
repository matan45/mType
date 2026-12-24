class Part { public function m(): void { } }
class Base { protected Part? part = new Part(); }
class Derived extends Base {
    public function f(): void {
        if (super.part != null) {
            this.part = null;
            super.part.m();
        }
    }
}
new Derived().f();
