// MYT-582 AC4: each Java-shaped overload through a class-typed receiver
// (StreamImpl<Int>, ArrayList<Int>) and an interface-typed one (Stream<Int>,
// List<Int>, Collection<Int>).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [4, 1, 3, 2];

StreamImpl<Int> cls = (StreamImpl<Int>) Streams::of<Int>(data);
Int[] byClass = cls.sorted((a, b) -> b.getValue() - a.getValue()).toArray();
print("class sorted(cmp): " + byClass[0] + " " + byClass[3]);
StreamImpl<Int> cls2 = (StreamImpl<Int>) Streams::of<Int>(data);
print("class reduce(id, op): " + cls2.reduce(100, (a, b) -> a + b));

Stream<Int> iface = Streams::of<Int>(data);
Int[] byIface = iface.sorted((a, b) -> a.getValue() - b.getValue()).toArray();
print("interface sorted(cmp): " + byIface[0] + " " + byIface[3]);
Stream<Int> iface2 = Streams::of<Int>(data);
print("interface reduce(id, op): " + iface2.reduce(0, (a, b) -> a + b));

ArrayList<Int> list = new ArrayList<Int>();
list.add(2);
list.add(0, 1);
List<Int> asList = list;
asList.add(2, 3);
asList.add(4);
Collection<Int> asCollection = list;
asCollection.add(5);
print("lists: " + list.toString());

// Expected output:
// class sorted(cmp): 4 1
// class reduce(id, op): 110
// interface sorted(cmp): 1 4
// interface reduce(id, op): 10
// lists: [1, 2, 3, 4, 5]
