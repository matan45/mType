// MYT-498: a static method of a generic parent, called through the subclass
// and unqualified from it; a protected one too. The compile-time check and
// the run-time protected-access check both looked the parent up by
// "Base<Tag>" ("Static method 'hi' not found", "Cannot access protected
// method 'hid'").
class Tag { }

class Base<T> {
    public static function hi(): string { return "hi"; }
    protected static function hid(): string { return "hidden"; }
}

class Sub extends Base<Tag> {
    public constructor() { }
    public static function greet(): string { return hi(); }
    public function secret(): string { return hid() + " " + Base::hid(); }
}

print(Sub::hi());
print(Sub::greet());
print(new Sub().secret());

// Expected output:
// hi
// hi
// hidden hidden
