class Base { protected bool flag = true; }
class Derived extends Base {
    public function f(): void { super.flag += 1; }
}
new Derived().f();
