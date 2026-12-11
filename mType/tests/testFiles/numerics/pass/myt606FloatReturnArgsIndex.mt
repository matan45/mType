// MYT-606: an int returned from a float function, passed to a float
// parameter of a function or constructor, or stored into a float[] element
// or literal is a float. (Methods reject an int argument for a float
// parameter at compile time, so they are not exercised here.)
class P {
    public float x;
    public constructor(float x) { this.x = x; }
}

function three(): float {
    return 3;
}

function half(float x): float {
    return x / 2;
}

print(three() / 2);
print(half(7));
print(half(1) > 0.4);
P p = new P(9);
print(p.x / 2);
float[] a = new float[2];
a[0] = 3;
print(a[0] / 2);
float[] lit = [1, 2.5];
print(lit[0] / 2);

// Expected output:
// 1.5
// 3.5
// true
// 4.5
// 1.5
// 0.5
