// MYT-750: an argument that fits the method of none of the bounds.
import * from "../../lib/primitives/Int.mt";
interface Texts { function put(string s): string; }
interface Numbers { function put(int n): string; }
class Store implements Texts, Numbers {
    public constructor() { }
    public function put(string s): string { return "text"; }
    public function put(int n): string { return "number"; }
}
function <T extends Texts, T extends Numbers> two(T store): string { return store.put(new Store()); }
print(two(new Store()));
