// MYT-574: forEach(Consumer<T>) on Collection, in iteration order, through class-
// and interface-typed receivers. A null action throws IllegalArgumentException.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

ArrayList<Int> al = new ArrayList<Int>();
LinkedList<Int> ll = new LinkedList<Int>();
ArrayQueue<Int> aq = new ArrayQueue<Int>();
Stack<Int> st = new Stack<Int>();
HashSet<Int> hs = new HashSet<Int>();
for (int i = 1; i <= 3; i++) {
    al.add(new Int(i));
    ll.add(new Int(i * 10));
    aq.add(new Int(i * 100));
    st.push(new Int(i));
}
hs.add(new Int(7));

al.forEach(x -> print("ArrayList " + x.getValue()));
List<Int> li = ll;
li.forEach(x -> print("LinkedList via List " + x.getValue()));
Collection<Int> co = aq;
co.forEach(x -> print("ArrayQueue via Collection " + x.getValue()));
st.forEach(x -> print("Stack " + x.getValue()));
hs.forEach(x -> print("HashSet " + x.getValue()));

// A null that reaches forEach() at run time: a field nothing has set. A
// `Consumer<Int>?` argument is a compile error since MYT-615.
class Unset { public Consumer<Int> action; }
try {
    al.forEach(new Unset().action);
} catch (IllegalArgumentException e) {
    print("null action: " + e.getMessage());
}

// Expected output:
// ArrayList 1
// ArrayList 2
// ArrayList 3
// LinkedList via List 10
// LinkedList via List 20
// LinkedList via List 30
// ArrayQueue via Collection 100
// ArrayQueue via Collection 200
// ArrayQueue via Collection 300
// Stack 3
// Stack 2
// Stack 1
// HashSet 7
// null action: Collection.forEach: action cannot be null
