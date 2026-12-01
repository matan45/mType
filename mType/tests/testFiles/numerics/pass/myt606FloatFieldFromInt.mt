// MYT-606: an int stored into a float field is a float on every store path:
// constructor auto-binding, field and static initializers, `obj.f = 2`,
// `this.f = 2`, an unqualified `f = 2` in a method, `super.f = 2`,
// `C::s = 2` and `arr[i].f = 2`. `show` divides by 2, so an int still in
// the field would print an integer quotient. (The constructor body is not
// empty: auto-binding is skipped for an empty body, a separate bug.)
class Base {
    public float inherited;
    public constructor() {}
}

class H extends Base {
    public float r;
    public float init = 3;
    public float bound;
    public static float s;
    public static float sInit = 5;

    public constructor(int bound) : super() {
        this.r = 0;
    }

    public function setThis(int v): void { this.r = v; }
    public function setBare(int v): void { r = v; }
    public function setSuper(int v): void { super.inherited = v; }
}

function show(float x): void {
    print(x / 2);
}

H h = new H(7);
show(h.bound);
show(h.init);
h.r = 2;
show(h.r);
print(h.r > 1.5);
print(h.r == 2.0);
h.setThis(5);
show(h.r);
h.setBare(9);
show(h.r);
h.setSuper(3);
show(h.inherited);
H::s = 1;
show(H::s);
show(H::sInit);
H[] hs = [new H(0)];
hs[0].r = 11;
show(hs[0].r);

// Expected output:
// 3.5
// 1.5
// 1
// true
// true
// 2.5
// 4.5
// 1.5
// 0.5
// 2.5
// 5.5
