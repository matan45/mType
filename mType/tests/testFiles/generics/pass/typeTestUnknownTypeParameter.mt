// `isClassOf Pair<A>` in a lambda. In a class, `A` is known from `this`. A
// lambda that left its generic function does not know `A`: a Pair<X> is then
// not reported as a `Pair<A>`, and an `A` of its caller is not taken for it.
class X { public constructor() { } }
class Y { public constructor() { } }
class Pair<A> { public constructor() { } }

interface Test { function run(Object o): bool; }
interface Make { function run(): Object; }

class Tests<A> {
    public constructor() { }
    public function pairTest(): Test { return o -> o isClassOf Pair<A>; }
}

function <A> pairTest(): Test { return o -> o isClassOf Pair<A>; }
function <A> pairMaker(): Make { return () -> new Pair<A>(); }
function <A> call(Test test, Object o): bool { return test.run(o); }

Test known = new Tests<X>().pairTest();
print("known " + known.run(new Pair<X>()) + " " + known.run(new Pair<Y>()));
print("known in a generic caller " + call<Y>(known, new Pair<X>()) + " " + call<Y>(known, new Pair<Y>()));

Test unknown = pairTest<X>();
print("unknown " + unknown.run(new Pair<X>()) + " " + unknown.run(new Pair<Y>()));
print("unknown in a generic caller " + call<Y>(unknown, new Pair<Y>()));
Object made = pairMaker<X>().run();
print("made unknown " + unknown.run(made) + " " + (made isClassOf Pair<X>) + " " + (made isClassOf Pair));

int hits = 0;
Object pair = new Pair<X>();
for (int i = 0; i < 20000; i++) {
    if (known.run(pair)) { hits = hits + 1; }
    if (unknown.run(pair)) { hits = hits + 100000; }
}
print(hits);
