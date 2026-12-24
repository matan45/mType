class Base { protected int count = 3; }
class Derived extends Base {
    public function f(): void {
        bool wrong = super.count;
        print(wrong);
    }
}
new Derived().f();
