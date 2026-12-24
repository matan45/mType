// MYT-744: reflection takes a lambda where the interface it was made for fits.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Num { function run(int n): int; }
interface Printer { function show(int page): int; }
interface Child extends Num { }
interface Fn<A, B> { function apply(A a): B; }

class Target {
    public Num? field;
    public constructor() { }
    public function num(Num n): int { return n.run(1); }
    public function any(Object o): string { return (o isClassOf Num) + ""; }
    public function fn(Fn<Int, Int> f): int { return f.apply(new Int(4)).getValue(); }
    public function <T> open(T value): string { return "open"; }
}

function call(string method, Object argument): string {
    try {
        Object? result = Class::forName("Target").getMethod(method, 1).invoke(new Target(), [argument]);
        return result + "";
    } catch (Exception e) {
        return e.getMessage();
    }
}

Num num = n -> n + 10;
Child child = n -> n + 20;
Printer printer = page -> page;
Fn<Int, Int> ints = n -> n;
Object none = n -> n + 30;

print(call("num", num));
print(call("num", child));
print(call("num", none));
print(call("num", printer));
print(call("any", num) + " " + call("any", printer) + " " + call("any", none));
print(call("fn", ints));
print(call("open", printer));

print(Class::forName("Num").isInstance(child) + " " + Class::forName("Printer").isInstance(child) + " " +
      Class::forName("Object").isInstance(child));
Target target = new Target();
Class::forName("Target").getField("field").set(target, child);
Num? stored = target.field;
if (stored != null) { print(stored.run(1)); }
try {
    Class::forName("Target").getField("field").set(target, printer);
} catch (Exception e) {
    print(e.getMessage());
}
