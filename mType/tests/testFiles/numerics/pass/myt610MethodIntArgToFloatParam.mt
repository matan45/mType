// MYT-610: an int argument to a float method parameter is widened to a float
// at compile time (INT_TO_FLOAT), as for functions and constructors: instance,
// static (`Cls::m(x)`), interface, generic-class, `this.m(...)` and `?.`
// receivers, and in a hot loop. Methods used to reject it ("Method 'half'
// parameter 1 expects float but got int").
interface Halver {
    function halve(float x): float;
}

class Scale implements Halver {
    public constructor() {}
    public function half(float x): float { return x / 2; }
    public function halve(float x): float { return x / 2; }
    public static function third(float x): float { return x / 3; }
    public static function same(float x): float { return x; }
    public function twice(): float { return this.half(8) * 4; }
}

class Gen<T> {
    public T tag;
    public constructor(T tag) { this.tag = tag; }
    public function scaled(float x): float { return x * 2; }
}

Scale s = new Scale();
print(s.half(5));
print(Scale::third(1));
print(Scale::same(1000000));
Halver h = s;
print(h.halve(7));
Gen<Scale> g = new Gen<Scale>(s);
print(g.scaled(3));
print(s.twice());
Scale? maybe = s;
print(maybe?.half(9));
float acc = 0.0;
for (int r = 0; r < 3000; r = r + 1) {
    acc = acc + s.half(r % 4);
}
print(acc);

// Expected output:
// 2.5
// 0.333333
// 1e+06
// 3.5
// 6
// 16
// 4.5
// 2250
