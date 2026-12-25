// MYT-751: without super(...) the constructor calls Base(), which is private.
class Base {
    private constructor() { print("B"); }
    public constructor(int n) { print("n"); }
}
class Kid extends Base { public constructor() { } }
new Kid();
