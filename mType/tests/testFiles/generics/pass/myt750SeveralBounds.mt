// MYT-750: with several bounds that declare a method, their methods are the
// overloads of a call on the type parameter. The first bound used to decide alone.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Texts { function put(string s): string; function last(): string; }
interface Numbers { function put(int n): string; function put(int n, int times): string; }
interface Keyed<K> { function put(K key, string value): string; }
class Base { public constructor() { } public function put(bool b): string { return "bool " + b; } }
class Store extends Base implements Texts, Numbers, Keyed<String> {
    public constructor() : super() { }
    @Override
    public function put(bool b): string { return "store bool " + b; }
    public function put(string s): string { return "text " + s; }
    public function put(int n): string { return "number " + n; }
    public function put(int n, int times): string { return "numbers " + n + " " + times; }
    public function put(String key, string value): string { return "keyed " + key + " " + value; }
    public function last(): string { return "last"; }
}

function <T extends Texts, T extends Numbers> two(T store): string {
    return store.put("a") + ", " + store.put(1) + ", " + store.put(2, 3) + ", " + store.last();
}
function <T extends Base, T extends Texts, T extends Numbers> withClass(T store): string {
    return store.put(true) + ", " + store.put("b") + ", " + store.put(4);
}
function <T extends Numbers, T extends Keyed<String>> withGeneric(T store): string {
    return store.put(new String("k"), "v") + ", " + store.put(5, 6);
}
class Shelf<T extends Texts, T extends Numbers> {
    private T store;
    public constructor(T store) { this.store = store; }
    public function run(): string { return this.store.put("c") + ", " + this.store.put(7); }
}

print(two(new Store()));
print(withClass(new Store()));
print(withGeneric(new Store()));
print(new Shelf<Store>(new Store()).run());
int length = 0;
for (int i = 0; i < 3000; i++) { length += two(new Store()) == "text a, number 1, numbers 2 3, last" ? 1 : 0; }
print(length);

// Generic methods of two bounds.
interface One { function <A> of(A one): string; }
interface Two { function <A> of(A one, A other): string; }
class Both implements One, Two {
    public constructor() { }
    public function <A> of(A one): string { return "one"; }
    public function <A> of(A one, A other): string { return "two"; }
}
function <T extends One, T extends Two> count(T both): string { return both.of("a") + " " + both.of("a", "b"); }
print(count(new Both()));
