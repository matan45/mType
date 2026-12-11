// MYT-630 item 1: type arguments bind by position, not by name. The
// implementation declares the interface's two names in the other order
// (`<V, K>` for `<K, V>`), so its V is the first argument and its K the second.
interface Pairer {
    function <K, V> describe(Object first, Object second): string;
}
class Swapped implements Pairer {
    public constructor() { }
    public function <V, K> describe(Object first, Object second): string {
        string text = "";
        if (first isClassOf V) { text = text + "first=V"; }
        if (second isClassOf K) { text = text + " second=K"; }
        return text;
    }
}
class Dog { public constructor() { } }
class Cat { public constructor() { } }

Pairer p = new Swapped();
print(p.describe<Dog, Cat>(new Dog(), new Cat()));
Swapped direct = new Swapped();
print(direct.describe<Cat, Dog>(new Cat(), new Dog()));

// Expected output:
// first=V second=K
// first=V second=K
