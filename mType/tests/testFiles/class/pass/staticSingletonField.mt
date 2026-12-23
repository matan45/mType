// A static field may hold an instance of its own class: `new` runs no static
// initializer again, so this is not a circular initialization.
class Single {
    public static Single inst = new Single(4);
    public static int count = 7;
    public int n;

    constructor(int n) {
        this.n = n;
    }
}

class Chain {
    public static Chain first = new Chain();
    public static Holder holder = new Holder();
}

class Holder {
    public int size = 3;
}

print(Single::inst != null);
print(Single::inst.n);
print(Single::count);
print(Chain::first != null);
print(Chain::holder.size);
