// MYT-570 (bug 3): reflection Method.invoke on a store-backed HashMap or
// HashSet answers from the native store, like a direct call. It used to run
// the HashMap.mt / HashSet.mt body against the store's empty fields, so
// size() returned 0. The GridKey map runs the .mt bodies and is the control.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";

class GridKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(GridKey other): bool { return this.row == other.row && this.col == other.col; }
}

function oneArg(Object a): Object[] {
    Object[] args = new Object[1];
    args[0] = a;
    return args;
}

function twoArgs(Object a, Object b): Object[] {
    Object[] args = new Object[2];
    args[0] = a;
    args[1] = b;
    return args;
}

function main(): void {
    Object[] noArgs = new Object[0];
    HashMap<Int, Int> store = new HashMap<Int, Int>();
    HashMap<GridKey, Int> script = new HashMap<GridKey, Int>();
    for (int i = 1; i <= 3; i++) {
        store.put(new Int(i), new Int(10 * i));
        script.put(new GridKey(i, i), new Int(10 * i));
    }

    Class mapClass = Class::forName("HashMap");
    Method size = mapClass.getMethod("size", 0);
    Method containsKey = mapClass.getMethod("containsKey", 1);
    Method get = mapClass.getMethod("get", 1);
    Method put = mapClass.getMethod("put", 2);

    print("store size: direct " + store.size() + ", reflect " + size.invoke(store, noArgs));
    print("script size: direct " + script.size() + ", reflect " + size.invoke(script, noArgs));
    print("store containsKey 2: reflect " + containsKey.invoke(store, oneArg(new Int(2))));
    print("script containsKey (2,2): reflect " + containsKey.invoke(script, oneArg(new GridKey(2, 2))));
    print("store get 3: reflect " + get.invoke(store, oneArg(new Int(3))));
    print("script get (3,3): reflect " + get.invoke(script, oneArg(new GridKey(3, 3))));
    put.invoke(store, twoArgs(new Int(4), new Int(40)));
    put.invoke(script, twoArgs(new GridKey(4, 4), new Int(40)));
    print("store after reflect put: size " + store.size() + ", get 4 " + store.get(new Int(4)));
    print("script after reflect put: size " + script.size() + ", get (4,4) " + script.get(new GridKey(4, 4)));

    HashSet<String> words = new HashSet<String>();
    words.add(new String("alpha"));
    words.add(new String("beta"));
    Class setClass = Class::forName("HashSet");
    Method add = setClass.getMethod("add", 1);
    Method contains = setClass.getMethod("contains", 1);
    Method setSize = setClass.getMethod("size", 0);
    print("set add new: reflect " + add.invoke(words, oneArg(new String("gamma"))));
    print("set add existing: reflect " + add.invoke(words, oneArg(new String("alpha"))));
    print("set contains gamma: reflect " + contains.invoke(words, oneArg(new String("gamma"))) +
          ", direct " + words.contains(new String("gamma")));
    print("set size: direct " + words.size() + ", reflect " + setSize.invoke(words, noArgs));
}
main();

// Expected output:
// store size: direct 3, reflect 3
// script size: direct 3, reflect 3
// store containsKey 2: reflect true
// script containsKey (2,2): reflect true
// store get 3: reflect 30
// script get (3,3): reflect 30
// store after reflect put: size 4, get 4 40
// script after reflect put: size 4, get (4,4) 40
// set add new: reflect true
// set add existing: reflect false
// set contains gamma: reflect true, direct true
// set size: direct 3, reflect 3
