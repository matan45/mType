// MYT-630 item 1: type arguments bind by position to the method that runs, so
// an override declares as many method type parameters as the method it
// overrides.
class Base {
    public constructor() { }
    public function <T> accepts(Object value): bool { return value isClassOf T; }
}
class Sub extends Base {
    public constructor() : super() { }
    public function <A, B> accepts(Object value): bool { return value isClassOf B; }
}

Base b = new Sub();
print(b.accepts<Object>(new Sub()));
