// MYT-655: a fresh slot of `new Animal[n]` is null for n >= 16 too, before and
// after the creating function is JIT-compiled. The interpreter used to build
// the array with one column per field, whose fresh slots read as objects.
class Animal {
    public string name;
    public constructor(string name) { this.name = name; }
}

function firstIsNull(): bool {
    Animal[] herd = new Animal[20];
    return herd[0] == null;
}

bool first = firstIsNull();
int nullCount = 0;
for (int i = 0; i < 20000; i = i + 1) {
    if (firstIsNull()) { nullCount = nullCount + 1; }
}
print("first call: " + first);
print("null in " + nullCount + " of 20000");

// Expected output:
// first call: true
// null in 20000 of 20000
