// MYT-612: string concatenation and print call a class's toString(),
// declared on the class or inherited from a parent, in both tiers (Java and
// C# do). They formatted the object from its fields ("<object>") and never
// called it. A class without toString() keeps that format.
class Dog {
    public string name;
    public constructor(string n) { this.name = n; }
    public function toString(): string { return "Dog(" + this.name + ")"; }
}

class Puppy extends Dog {
    public constructor(string n) : super(n) {}
}

class Plain {
    public int a;
    public constructor(int a) { this.a = a; }
}

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function toString(): string { return "(" + this.x + "," + this.y + ")"; }
}

function describe(Dog d): string {
    return "hot " + d;
}

Dog d = new Dog("rex");
Object o = new Puppy("bit");
print("concat " + d);
print("parent " + new Puppy("pip"));
print("through Object " + o);
print("value class " + new Point(1, 2));
Dog[] dogs = [new Dog("a"), new Dog("b")];
print("array " + dogs);
string chain = "a " + d + " b " + new Point(3, 4) + " c";
print(chain);
print(d);
print(new Point(5, 6));
print("plain " + new Plain(3));

string last = "";
for (int i = 0; i < 300; i = i + 1) {
    last = describe(new Dog("j" + i));
}
print(last);

// Expected output:
// concat Dog(rex)
// parent Dog(pip)
// through Object Dog(bit)
// value class (1,2)
// array [Dog(a), Dog(b)]
// a Dog(rex) b (3,4) c
// Dog(rex)
// (5,6)
// plain <object>
// hot Dog(j299)
