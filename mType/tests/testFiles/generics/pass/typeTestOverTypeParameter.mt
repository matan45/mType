// `isClassOf` with a type parameter inside the tested type: `Pair<A>` was
// compared by its spelling, so a Pair<X> was never a `Pair<A>`.
import * from "../../lib/primitives/Int.mt";

class X { public constructor() { } }
class Y { public constructor() { } }
class SubX extends X { public constructor() : super() { } }

interface Tagged<T> { function tag(): T?; }

class Two<K, V> { public constructor() { } }

class Pair<A> {
    public constructor() { }
    public function same(Object? o): bool { return o isClassOf Pair<A>; }
    public function nullableSame(Object o): bool { return o isClassOf Pair<A?>; }
    public function nested(Object o): bool { return o isClassOf Pair<Pair<A>>; }
    public function array(Object o): bool { return o isClassOf A[]; }
    public function pairs(Object o): bool { return o isClassOf Pair<A>[]; }
    public function mixed(Object o): bool { return o isClassOf Two<A, Int>; }
    public function tagged(Object o): bool { return o isClassOf Tagged<A>; }
    public function <B> both(Object o): bool { return o isClassOf Two<A, B>; }
    public function own(): bool { Object o = new Pair<A>(); return o isClassOf Pair<A>; }
    public function kind(Object o): string {
        string kind = "other";
        match (o) {
            case A value -> { kind = "element"; }
            case Pair value -> { kind = "pair"; }
        }
        return kind;
    }
}

class SubPair extends Pair<X> implements Tagged<X> {
    public constructor() : super() { }
    public function tag(): X? { return null; }
}

function <A> isPair(Object o): bool { return o isClassOf Pair<A>; }
function <T> forwarded(Object o): bool { return isPair<Pair<T>>(o); }
function <T> madeHere(): bool { Object o = new Pair<T>(); return o isClassOf Pair<T>; }

Pair<X> pair = new Pair<X>();
print("same " + pair.same(new Pair<X>()) + " " + pair.same(new Pair<Y>()) + " " + pair.same(null));
print("invariant " + pair.same(new Pair<SubX>()));
print("subclass " + pair.same(new SubPair()) + " " + new Pair<Y>().same(new SubPair()));
print("nullable " + pair.nullableSame(new Pair<X>()));
print("nested " + pair.nested(new Pair<Pair<X>>()) + " " + pair.nested(new Pair<Pair<Y>>()));
print("array " + pair.array(new X[2]) + " " + pair.array(new Y[2]));
print("pairs " + pair.pairs(new Pair<X>[2]) + " " + pair.pairs(new Pair<Y>[2]));
print("mixed " + pair.mixed(new Two<X, Int>()) + " " + pair.mixed(new Two<Y, Int>()));
print("interface " + pair.tagged(new SubPair()) + " " + new Pair<Y>().tagged(new SubPair()));
print("both " + pair.both<Y>(new Two<X, Y>()) + " " + pair.both<X>(new Two<X, Y>()));
print("own " + pair.own());
print("match " + pair.kind(new X()) + " " + pair.kind(new SubX()) + " " + pair.kind(pair) + " " + pair.kind(new Y()));
print("function " + isPair<X>(pair) + " " + isPair<Y>(pair));
print("forwarded " + forwarded<X>(new Pair<Pair<X>>()) + " " + forwarded<Y>(new Pair<Pair<X>>()));
print("made " + madeHere<X>());

// Hot: the compiled code answers the same.
int hits = 0;
Object other = new Pair<Y>();
for (int i = 0; i < 20000; i++) {
    if (pair.same(pair)) { hits = hits + 1; }
    if (pair.same(other)) { hits = hits + 100000; }
    if (isPair<Y>(other)) { hits = hits + 1; }
}
print(hits);
