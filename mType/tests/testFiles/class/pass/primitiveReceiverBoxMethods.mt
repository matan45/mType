import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

// A call on a primitive runs the method of its box class.
class Shelf { public static int count = 7; public string label = "abc"; }

int n = 3;
int[] xs = [5, 6];
Shelf shelf = new Shelf();
print(n.toString() + " " + n.getValue() + " " + n.equals(3) + " " + n.equals(new Int(4)));
print(n.compareTo(4));
print(n.add(4).getValue());
print((1 + 2).toString() + (n > 2).toString());
print(xs[1].toString() + xs.length.toString());
print("abc".length());
print(shelf.label.startsWith("ab").getValue());
print("a,b".substring(1, 1).getValue());
print(Shelf::count.toString());
float half = 0.5;
print(half.toString() + " " + half.compareTo(1.5));
print(n.getClass().getName() + " " + "a".getClass().getName());
