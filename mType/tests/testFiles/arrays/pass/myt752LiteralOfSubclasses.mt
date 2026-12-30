// MYT-752 (4): a literal for an array of a generic type takes any value that
// can be assigned to an element: a variable, a call, objects of different
// classes. Only a `new` of exactly the element type used to be accepted.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";

function filled(int size): ArrayList<Int> {
    ArrayList<Int> list = new ArrayList<Int>();
    for (int i = 0; i < size; i++) { list.add(i); }
    return list;
}

ArrayList<Int> one = filled(1);
List<Int>[] lists = [one, filled(2), new LinkedList<Int>()];
for (int i = 0; i < lists.length; i++) { print(lists[i].size()); }
lists[2].add(7);
print(lists[2].get(0));

Object asObject = lists;
print(asObject isClassOf List<Int>[]);

List<Int>[][] grid = [[one], [one, filled(3)]];
print(grid[1][1].size());

int total = 0;
for (int i = 0; i < 3000; i++) {
    List<Int>[] pair = [one, new ArrayList<Int>()];
    total = total + pair[0].size() + pair[1].size();
}
print(total);
