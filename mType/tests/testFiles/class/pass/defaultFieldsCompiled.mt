// MYT-742: a field without an initializer holds 0, 0.0, false or "" also when
// compiled code creates the object. It held null there: `==` was false and
// arithmetic failed with "Invalid binary operation".
class Plain { public int n; public float x; public bool b; public string s; }
class Assigned {
    public int n;
    public int given;
    public constructor(int given) { this.given = given; }
}
class Doubled {
    public int n;
    public int given;
    public constructor(int given) { this.given = given * 2; }
}
class Empty { public int n; public constructor() { } }
class Base { public int n; }
class Child extends Base { public int n; public int own; public constructor(): super() { } }
class Heir extends Base { public string name; }
class Crate<T> { public T? item; public int count; }
value class Pair { public int a; public int b; public constructor(int a) { this.a = a; } }

class Loops {
    public static Plain? kept;

    public static function plain(int n): int {
        int right = 0;
        for (int i = 0; i < n; i++) {
            Plain p = new Plain();
            if (p.n == 0 && p.x == 0.0 && !p.b && p.s == "") { right++; }
        }
        return right;
    }

    public static function keptOnes(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Plain p = new Plain();
            Loops::kept = p;
            sum = sum + p.n + 1;
        }
        return sum;
    }

    public static function constructed(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Assigned a = new Assigned(1);
            Doubled d = new Doubled(1);
            Empty e = new Empty();
            sum = sum + a.n + a.given + d.n + d.given + e.n;
        }
        return sum;
    }

    public static function inherited(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Child c = new Child();
            Base b = c;
            Heir h = new Heir();
            sum = sum + c.n + b.n + c.own + h.n + 1;
            if (h.name != "") { sum = sum + 1000; }
        }
        return sum;
    }

    public static function generic(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Crate<Plain> c = new Crate<Plain>();
            Pair p = new Pair(i);
            sum = sum + c.count + p.b;
            if (c.item == null) { sum++; }
        }
        return sum;
    }

    // The equals and hashCode the compiler generates read both objects.
    public static function equalOnes(int n): int {
        int equal = 0;
        for (int i = 0; i < n; i++) {
            Heir a = new Heir();
            Heir b = new Heir();
            b.n = i % 4;
            if (a.equals(b)) { equal++; }
            if (a.hashCode() == b.hashCode()) { equal = equal + 10000; }
        }
        return equal;
    }
}

// Once before and once after each function is compiled.
for (int round = 0; round < 2; round++) {
    print(Loops::plain(2000));
    print(Loops::keptOnes(2000));
    print(Loops::constructed(2000));
    print(Loops::inherited(2000));
    print(Loops::generic(2000));
    print(Loops::equalOnes(2000));
}
