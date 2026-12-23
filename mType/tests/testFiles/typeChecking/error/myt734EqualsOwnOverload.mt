// MYT-734: a primitive is no Object, so the call does not fall back to
// Object's equals.
class P {
    public constructor() { }
    public function equals(P o): bool { return true; }
}
print(new P().equals(5));
