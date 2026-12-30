// `isClassOf Pair<A>` in a lambda. In a class, `A` is known from `this`; a
// lambda made by a generic function keeps the function's `A` after it returned.
// An `A` of the lambda's caller is not taken for it.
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

Test returned = pairTest<X>();
print("returned " + returned.run(new Pair<X>()) + " " + returned.run(new Pair<Y>()));
print("returned in a generic caller " + call<Y>(returned, new Pair<Y>()));
Object made = pairMaker<X>().run();
print("made returned " + returned.run(made) + " " + (made isClassOf Pair<X>) + " " + (made isClassOf Pair));

int hits = 0;
Object pair = new Pair<X>();
for (int i = 0; i < 20000; i++) {
    if (known.run(pair)) { hits = hits + 1; }
    if (returned.run(pair)) { hits = hits + 100000; }
}
print(hits);
