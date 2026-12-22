// MYT-655: element field reads, element field writes and whole-element reads
// on an object array of 64. Arrays of 16+ used to be stored by field; since
// MYT-655 every object array stores the objects themselves.
class Particle {
    public int x;
    public int v;
    public constructor(int x, int v) {
        this.x = x;
        this.v = v;
    }
}

function step(Particle[] ps): int {
    int sum = 0;
    for (int i = 0; i < ps.length; i = i + 1) {
        ps[i].x = ps[i].x + ps[i].v;
        Particle p = ps[i];
        sum = sum + p.x;
    }
    return sum;
}

Particle[] ps = new Particle[64];
for (int i = 0; i < 64; i = i + 1) {
    ps[i] = new Particle(i, 1);
}
int last = 0;
for (int j = 0; j < 20000; j = j + 1) {
    last = step(ps);
}
print("object_array_field_hot last=" + last);

// Expected output:
// object_array_field_hot last=1282016
