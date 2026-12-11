// MYT-566: drives HashMap<Int, Int> (native Int-key store) through Map<Int, Int>-
// typed receivers: the full Map surface plus Iterable<K>, with int literals
// autoboxed into Int parameters and putAll taking a Map-typed argument.
// Class twin: ifaceMapHashMapNativeKeyClassTwin.mt (identical .expected).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

function countSum(Int[] arr): string {
    int s = 0;
    for (int i = 0; i < arr.length; i = i + 1) {
        s = s + arr[i].getValue();
    }
    return "" + arr.length + "/" + s;
}

function countSumIter(Iterator<Int> it): string {
    int n = 0;
    int s = 0;
    while (it.hasNext()) {
        s = s + it.next().getValue();
        n = n + 1;
    }
    it.close();
    return "" + n + "/" + s;
}

function main(): void {
    Map<Int, Int> m = new HashMap<Int, Int>();
    print("empty at start: " + m.isEmpty());
    Int p1 = m.put(1, 10);
    print("put 1 previous is null: " + (p1 == null));
    m.put(2, 20);
    m.put(3, 30);
    Int p2 = m.put(2, 22);
    print("put 2 previous: " + p2.getValue());
    print("size: " + m.size());
    print("get 2: " + m.get(2).getValue());
    Int absent = m.get(9);
    print("get 9 is null: " + (absent == null));
    print("containsKey 3: " + m.containsKey(3));
    print("containsKey 9: " + m.containsKey(9));
    print("containsValue 30: " + m.containsValue(30));
    print("containsValue 20: " + m.containsValue(20));
    print("remove 1: " + m.remove(1));
    print("remove 1 again: " + m.remove(1));
    print("size after remove: " + m.size());
    print("keys count/sum: " + countSum(m.getKeys()));
    print("values count/sum: " + countSum(m.getValues()));
    print("toArray count/sum: " + countSum(m.toArray()));
    print("iterator count/sum: " + countSumIter(m.iterator()));

    Map<Int, Int> other = new HashMap<Int, Int>();
    other.put(3, 33);
    other.put(4, 40);
    m.putAll(other);
    print("size after putAll: " + m.size());
    print("get 3 after putAll: " + m.get(3).getValue());
    print("get 4 after putAll: " + m.get(4).getValue());
    print("hashCode stable: " + (m.hashCode() == m.hashCode()));

    m.clear();
    print("size after clear: " + m.size());
    print("empty after clear: " + m.isEmpty());
    print("containsKey 2 after clear: " + m.containsKey(2));
    print("other untouched: " + other.size());
}
main();

// Expected output:
// empty at start: true
// put 1 previous is null: true
// put 2 previous: 20
// size: 3
// get 2: 22
// get 9 is null: true
// containsKey 3: true
// containsKey 9: false
// containsValue 30: true
// containsValue 20: false
// remove 1: true
// remove 1 again: false
// size after remove: 2
// keys count/sum: 2/5
// values count/sum: 2/52
// toArray count/sum: 2/5
// iterator count/sum: 2/5
// size after putAll: 3
// get 3 after putAll: 33
// get 4 after putAll: 40
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// containsKey 2 after clear: false
// other untouched: 2
