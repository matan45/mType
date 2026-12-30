// A static method may stand beside an inherited instance method of other
// parameters, and a private one is not inherited.
class Base {
    private function secret(): string { return "base secret"; }
    public function reveal(): string { return this.secret(); }
    public function size(int n): string { return "instance " + n; }
    public static function make(): string { return "base make"; }
}
class Sub extends Base {
    public static function secret(): string { return "sub secret"; }
    public static function size(string s): string { return "static " + s; }
    public static function make(): string { return "sub make"; }
    public static function toString(int radix): string { return "radix " + radix; }
}
Sub sub = new Sub();
print(sub.reveal());
print(Sub::secret());
print(sub.size(3));
print(Sub::size("s"));
print(Base::make());
print(Sub::make());
print(Sub::toString(16));
