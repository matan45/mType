// MYT-573: methods written once in the abstract bases (toString, equals,
// hashCode, addAll, indexOf, the set algebra, putAll) called 2000 times through
// interface-typed receivers, so the base bodies and the concrete primitives
// they call are compiled. Totals must match the cold arithmetic.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Int[] items = [new Int(4), new Int(8), new Int(15), new Int(16)];
int equalLists = 0;
int textLength = 0;
int indexSum = 0;
int unionSizes = 0;
int mapSizes = 0;
int hashMatches = 0;
for (int round = 0; round < 2000; round++) {
    List<Int> a = new ArrayList<Int>();
    List<Int> b = new LinkedList<Int>();
    a.addAll(items);
    b.addAll(items);
    if (a.equals(b)) { equalLists = equalLists + 1; }
    if (a.hashCode() == b.hashCode()) { hashMatches = hashMatches + 1; }
    indexSum = indexSum + b.indexOf(new Int(15)) + b.lastIndexOf(new Int(4));

    Collection<Int> st = new Stack<Int>();
    st.addAll(items);
    textLength = textLength + st.toString().length();

    Set<Int> s1 = new HashSet<Int>();
    Set<Int> s2 = new HashSet<Int>();
    s1.addAll(items);
    s2.add(new Int(round % 5));
    unionSizes = unionSizes + s1.union(s2).size();

    Map<Int, Int> m1 = new HashMap<Int, Int>();
    Map<Int, Int> m2 = new HashMap<Int, Int>();
    m1.put(new Int(1), new Int(1));
    m2.put(new Int(round % 3), new Int(2));
    m1.putAll(m2);
    mapSizes = mapSizes + m1.size();
}
print("equal lists " + equalLists + ", matching hashes " + hashMatches + ", index sum " + indexSum);
print("stack text " + textLength + ", union sizes " + unionSizes + ", map sizes " + mapSizes);

// Expected output:
// equal lists 2000, matching hashes 2000, index sum 4000
// stack text 28000, union sizes 9600, map sizes 3333
