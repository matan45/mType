// MYT-605: real casts are still casts under the follow-token rule: primitive
// keyword targets, a class followed by a name, `(`, or `new`, array targets,
// type-parameter targets and chained casts.
class Animal {
    public constructor() {}
    public function name(): string { return "animal"; }
}

class Dog extends Animal {
    public constructor() {}
    public function name(): string { return "dog"; }
}

class Num { public int v; public constructor(int v) { this.v = v; } }

function <T> asT(Object o): T {
    return (T) o;
}

float f = 2.7;
print((int) f);
Object o = new Num(3);
Num n = (Num) o;
print(n.v);
print(((Num) o).v);
Num m = (Num) new Num(4);
print(m.v);
Animal a1 = new Dog();
Dog d = (Dog)(Animal)a1;
print(d.name());
Object arr = new Num[2];
Num[] back = (Num[]) arr;
print(back.length);
Num t = asT<Num>(o);
print(t.v);

// Expected output:
// 2
// 3
// 3
// 4
// dog
// 2
// 3
