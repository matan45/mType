// MYT-728: @Data / @EqualsAndHashCode on a generic class compare the fields,
// a `T` that is null included; a subclass composes with its parent.
import * from "../../lib/primitives/String.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
    public function equals(Object other): bool { return other isClassOf Apple && ((Apple) other).grams == this.grams; }
    public function hashCode(): int { return this.grams; }
}

@EqualsAndHashCode @AllArgsConstructor
class Pair<A, B> { private A first; private B second; private int n; }

@Data @AllArgsConstructor
class Named<T> extends Pair<T, T> { private string name; }

Pair<Apple, String> p = new Pair<Apple, String>(new Apple(1), "x", 2);
print(p.equals(new Pair<Apple, String>(new Apple(1), "x", 2)));
print(p.hashCode() == new Pair<Apple, String>(new Apple(1), "x", 2).hashCode());
print(p.equals(new Pair<Apple, String>(new Apple(9), "x", 2)));
print(p.equals(new Pair<Apple, String>(new Apple(1), "x", 3)));

Pair<Apple?, String?> none = new Pair<Apple?, String?>(null, null, 0);
print(none.equals(new Pair<Apple?, String?>(null, null, 0)));
print(none.hashCode() == new Pair<Apple?, String?>(null, null, 0).hashCode());
print(none.equals(p));

Named<Apple> a = new Named<Apple>(new Apple(1), new Apple(2), 3, "n");
print(a.equals(new Named<Apple>(new Apple(1), new Apple(2), 3, "n")));
print(a.equals(new Named<Apple>(new Apple(1), new Apple(5), 3, "n")));
print(a.equals(new Named<Apple>(new Apple(1), new Apple(2), 3, "m")));
