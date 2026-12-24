class Base { protected int count = 3; }
class Derived extends Base {
    public function f(): void {
        string wrong = (super.count = 5);
        print(wrong);
    }
}
new Derived().f();
