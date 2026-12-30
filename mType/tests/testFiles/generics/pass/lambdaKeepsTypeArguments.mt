// A lambda reads the type arguments of the generic function or method that made
// it, also after that call returned and when the caller names its own the same.
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/exceptions/Exception.mt";

class X { public constructor() { } }
class Y extends X { public constructor() { } }
class Pair<A> { public constructor() { } }
interface Test { function run(Object o): bool; }
interface Make { function run(): Object; }
interface Outer { function make(): Test; }
interface Later { function async run(Object o): Promise<Bool>; }

function <A> made(): Test { return o -> o isClassOf A; }
function <A> madePair(): Test { return o -> o isClassOf Pair<A>; }
function <A> maker(): Make { return () -> new Pair<A>(); }
function <A> nested(): Outer { return () -> { return o -> o isClassOf Pair<A>; }; }
function <A> casting(): Test { return o -> { A a = (A) o; return a != null; }; }
function <A> isIt(Object o): bool { return o isClassOf A; }
function <A> forwarding(): Test { return o -> isIt<A>(o); }
function <A> later(): Later {
    return async o -> { bool first = o isClassOf A; await delay(1); return new Bool(first && o isClassOf A); };
}
function <A> call(Test t, Object o): bool { return t.run(o); }

class Factory<T> {
    public Test kept;
    public constructor() { this.kept = o -> false; }
    public function <A> keep(): void { this.kept = o -> o isClassOf A || o isClassOf Pair<T>; }
    public static function <A> fixed(): Test { return o -> o isClassOf Pair<A>; }
}

print(made<X>().run(new X()) + " " + made<Y>().run(new X()));
print(call<Y>(made<X>(), new X()) + " " + call<X>(made<Y>(), new X()));
print(madePair<X>().run(new Pair<X>()) + " " + madePair<X>().run(new Pair<Y>()));
print((maker<X>().run() isClassOf Pair<X>) + " " + (maker<Y>().run() isClassOf Pair<X>));
Test inner = nested<X>().make();
print(inner.run(new Pair<X>()) + " " + inner.run(new Pair<Y>()));
print(forwarding<Y>().run(new Y()) + " " + forwarding<Y>().run(new X()));
print(casting<X>().run(new Y()));
try {
    print(casting<Y>().run(new X()));
} catch (Exception e) {
    print("no cast");
}

Bool good = await later<X>().run(new X());
Bool bad = await later<Y>().run(new X());
print(good.toString() + " " + bad.toString());

Factory<X> factory = new Factory<X>();
factory.keep<Y>();
print(factory.kept.run(new Y()) + " " + factory.kept.run(new X()) + " " + factory.kept.run(new Pair<X>()));
print(Factory::fixed<Y>().run(new Pair<Y>()) + " " + Factory::fixed<Y>().run(new Pair<X>()));

Test one = madePair<X>();
Test two = madePair<Y>();
Object pair = new Pair<X>();
int hits = 0;
for (int i = 0; i < 20000; i++) {
    if (one.run(pair)) { hits++; }
    if (two.run(pair)) { hits--; }
}
print(hits);
