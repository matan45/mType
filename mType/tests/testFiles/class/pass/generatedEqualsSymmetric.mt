// A generated equals takes objects of one runtime class only, as Object's
// default does, so that x.equals(y) and y.equals(x) agree between a parent and
// its subclasses, whichever of them has fields of its own.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class A { public int p; public constructor(int p) { this.p = p; } }
class B extends A { public constructor(int p): super(p) { } }
class C extends A { public constructor(int p): super(p) { } }
class D extends A { public int q; public constructor(int p, int q): super(p) { this.q = q; } }
class E extends D { public constructor(int p, int q): super(p, q) { } }
abstract class F extends A { public constructor(int p): super(p) { } }
class G extends F { public constructor(int p): super(p) { } }
class T<V> extends A { public constructor(int p): super(p) { } }

@EqualsAndHashCode
class Named { public int id; public string name; public constructor(int id, string name) { this.id = id; this.name = name; } }
@EqualsAndHashCode
class Titled extends Named { public constructor(int id, string name): super(id, name) { } }

function pair(string label, Object x, Object y): void {
    print(label + " " + x.equals(y) + " " + y.equals(x));
}

pair("A A", new A(1), new A(1));
pair("A A2", new A(1), new A(2));
pair("B B", new B(1), new B(1));
pair("A B", new A(1), new B(1));
pair("B C", new B(1), new C(1));
pair("A D", new A(1), new D(1, 0));
pair("D D", new D(1, 2), new D(1, 2));
pair("D D3", new D(1, 2), new D(1, 3));
pair("D E", new D(1, 2), new E(1, 2));
pair("E E", new E(1, 2), new E(1, 2));
pair("A G", new A(1), new G(1));
pair("G G", new G(1), new G(1));
pair("A T", new A(1), new T<Int>(1));
pair("T T", new T<Int>(1), new T<Int>(1));
pair("Named Titled", new Named(1, "n"), new Titled(1, "n"));
pair("Titled Titled", new Titled(1, "n"), new Titled(1, "n"));

HashSet<Object> set = new HashSet<Object>();
set.add(new B(1));
set.add(new A(1));
set.add(new C(1));
set.add(new A(1));
print(set.size());

// Hot: compiled code answers the same.
A a = new A(7);
A b = new B(7);
int equal = 0;
for (int i = 0; i < 5000; i++) {
    if (a.equals(b)) { equal++; }
    if (b.equals(a)) { equal++; }
    if (a.equals(new A(7))) { equal += 10; }
    if (b.equals(new B(7))) { equal += 10; }
}
print(equal);
