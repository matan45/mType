// MYT-750: a private method is not inherited. Its class goes on calling it when
// a subclass has a method of the same name, and it is not in the way of one
// with other types. An abstract method is overridden whatever its access.
abstract class B {
    public constructor() { }
    private function f(int x): string { return "B.f"; }
    private function z(): string { return "B.z"; }
    abstract function area(): int;
    public function go(): string { return this.f(1) + " " + f(2) + " " + this.z() + " " + z() + " " + this.area() + area(); }
}
class D extends B {
    public constructor() : super() { }
    public function f(int x): string { return "D.f"; }
    public function f(float x): string { return "D.f(float)"; }
    public function z(): string { return "D.z"; }
    public function area(): int { return 4; }
}
class Up {
    public constructor() { }
    private function f(int x): string { return "Up.f"; }
    public function f(string x): string { return "Up.f(string)"; }
}
class Down extends Up {
    public constructor() : super() { }
    public function up(): string { return super.f("a") + " " + f("b"); }
}
D d = new D();
B b = d;
print(d.go());
print(b.go());
print(d.f(1) + " " + d.f(1.5) + " " + d.z() + " " + new Down().up());
int right = 0;
for (int i = 0; i < 3000; i++) { if (b.go() == "B.f B.f B.z B.z 44") { right++; } }
print(right);

// Expected output:
// B.f B.f B.z B.z 44
// B.f B.f B.z B.z 44
// D.f D.f(float) D.z Up.f(string) Up.f(string)
// 3000
