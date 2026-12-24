class Base { protected int count = 3; }
class Derived extends Base {
    public function f(): string { return super.count; }
}
print(new Derived().f());
