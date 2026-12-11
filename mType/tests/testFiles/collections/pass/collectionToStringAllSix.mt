// MYT-573: toString() is written once in AbstractCollection / AbstractMap.
// Lists, sets, queues and stacks print "[a, b, c]" in iteration order, maps
// "{k=v}"; empty forms are "[]" and "{}". print(x) and string concatenation use
// the same toString().
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

ArrayList<Int> al = new ArrayList<Int>();
LinkedList<Int> ll = new LinkedList<Int>();
HashSet<Int> hs = new HashSet<Int>();
ArrayQueue<Int> aq = new ArrayQueue<Int>();
Stack<Int> st = new Stack<Int>();
HashMap<String, Int> hm = new HashMap<String, Int>();

print("empty: " + al.toString() + " " + ll.toString() + " " + hs.toString() + " "
      + aq.toString() + " " + st.toString() + " " + hm.toString());

for (int i = 1; i <= 3; i++) {
    al.add(new Int(i));
    ll.add(new Int(i * 10));
    aq.enqueue(new Int(i));
    st.push(new Int(i));
}
hs.add(new Int(100));
hm.put(new String("only"), new Int(1));

print("ArrayList: " + al.toString());
print("LinkedList: " + ll.toString());
print("HashSet: " + hs.toString());
print("ArrayQueue: " + aq.toString());
print("Stack (top first): " + st.toString());
print("HashMap: " + hm.toString());

List<Int> viaList = al;
Collection<Int> viaCollection = st;
print("via List: " + viaList.toString());
print("via Collection: " + viaCollection.toString());
print(ll);
print("concat " + aq);

ArrayList<String> words = new ArrayList<String>();
words.add(new String("a"));
words.add(new String("b c"));
print("strings: " + words.toString());

// Expected output:
// empty: [] [] [] [] [] {}
// ArrayList: [1, 2, 3]
// LinkedList: [10, 20, 30]
// HashSet: [100]
// ArrayQueue: [1, 2, 3]
// Stack (top first): [3, 2, 1]
// HashMap: {only=1}
// via List: [1, 2, 3]
// via Collection: [3, 2, 1]
// [10, 20, 30]
// concat [1, 2, 3]
// strings: [a, b c]
