// MYT-582: Stream.sorted(Comparator) is the Java-shaped overload of sorted().
// The lambda takes its parameter types from the 1-arity overload; sorted()
// with no argument keeps natural order. Both through the Stream<T> interface
// receiver. (sortedWith, the older name, was removed by MYT-583.)
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(5));
list.add(new Int(2));
list.add(new Int(9));
list.add(new Int(1));

Int[] desc = list.stream().sorted((a, b) -> b.getValue() - a.getValue()).toArray();
string line = "";
for (Int n : desc) { line = line + n + " "; }
print("desc: " + line);

Int[] asc = list.stream().sorted().toArray();
line = "";
for (Int n : asc) { line = line + n + " "; }
print("natural: " + line);

Stream<Int> s = list.stream();
Int[] viaInterface = s.filter(x -> x.getValue() > 1).sorted((a, b) -> a.getValue() - b.getValue()).toArray();
line = "";
for (Int n : viaInterface) { line = line + n + " "; }
print("filtered asc: " + line);


// Expected output:
// desc: 9 5 2 1
// natural: 1 2 5 9
// filtered asc: 2 5 9
