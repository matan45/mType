// MYT-614 (item 6): hot indexOf / lastIndexOf / contains on an ArrayList<String>.
// Each compares this.data[i].equals(item) on an element of a T[] field; once
// compiled, that comparison was true for every element, so indexOf returned 0
// and contains() was true for an absent item. The Int case is
// ifaceListHotClassTwin.mt; this one covers the String box.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/String.mt";

function search(ArrayList<String> xs): int {
    int s = xs.indexOf(new String("s300"));
    s = s + xs.lastIndexOf(new String("s300"));
    if (xs.contains(new String("s599"))) {
        s = s + 1;
    }
    if (xs.contains(new String("absent"))) {
        s = s + 100000;
    }
    s = s + xs.indexOf(new String("absent"));
    return s;
}

function main(): void {
    ArrayList<String> xs = new ArrayList<String>();
    for (int i = 0; i < 600; i = i + 1) {
        xs.add(new String("s" + i));
    }
    int total = 0;
    int first = search(xs);
    for (int r = 0; r < 120; r = r + 1) {
        total = total + search(xs);
    }
    print("one search=" + first);
    print("total=" + total);
}
main();

// Expected output:
// one search=600
// total=72000
