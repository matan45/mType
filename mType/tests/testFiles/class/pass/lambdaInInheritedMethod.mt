// A lambda in an inherited method sees the private members of the class that
// declares the method, also when the object is of a subclass.
interface Reader { function run(): string; }
interface Outer { function make(): Reader; }

class Base {
    private string secret;
    public constructor() { this.secret = "s"; }
    private function hidden(): string { return "hidden " + this.secret; }
    public function reader(): Reader { return () -> this.hidden() + this.secret; }
    public function nested(): Outer { return () -> { return () -> this.hidden(); }; }
}
class Sub extends Base { public constructor() : super() { } }

print(new Base().reader().run());
print(new Sub().reader().run());
print(new Sub().nested().make().run());
