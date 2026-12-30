// MYT-574: List.sort(Comparator<T>) sorts in place through the shared SortUtils
// sort, on ArrayList and LinkedList and through List-typed receivers; sortWith
// is kept as an alias. A null comparator throws IllegalArgumentException.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

function fill(List<Int> xs): void {
    int[] values = [5, 1, 4, 2, 3];
    for (int i = 0; i < values.length; i++) {
        xs.add(new Int(values[i]));
    }
}

List<Int> a = new ArrayList<Int>();
List<Int> b = new LinkedList<Int>();
fill(a);
fill(b);
a.sort((x, y) -> x.getValue() - y.getValue());
b.sort((x, y) -> y.getValue() - x.getValue());
print("ArrayList ascending: " + a.toString());
print("LinkedList descending: " + b.toString());

ArrayList<String> words = new ArrayList<String>();
words.add(new String("pear"));
words.add(new String("fig"));
words.add(new String("banana"));
words.sort((x, y) -> x.length() - y.length());
print("sortWith alias by length: " + words.toString());

LinkedList<Int> one = new LinkedList<Int>();
one.add(new Int(1));
one.sort((x, y) -> x.getValue() - y.getValue());
print("single element: " + one.toString());

// A null that reaches sort() at run time: a field nothing has set. A
// `Comparator<Int>?` argument is a compile error since MYT-615.
class Unset { public Comparator<Int> comparator; }
try {
    a.sort(new Unset().comparator);
} catch (IllegalArgumentException e) {
    print("null comparator: " + e.getMessage());
}

// Expected output:
// ArrayList ascending: [1, 2, 3, 4, 5]
// LinkedList descending: [5, 4, 3, 2, 1]
// sortWith alias by length: [fig, pear, banana]
// single element: [1]
// null comparator: List.sort: comparator cannot be null
