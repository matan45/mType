class Part { }
class Base { protected Part part = new Part(); }
function take(int x): void { print(x); }
class Derived extends Base {
    public function f(): void { take(super.part); }
}
new Derived().f();
