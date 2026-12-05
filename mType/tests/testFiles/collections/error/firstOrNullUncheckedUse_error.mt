// Error (MYT-574): firstOrNull() returns Int?, so calling a method on the
// result without a null check must not compile.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
int v = xs.firstOrNull().getValue();
print("should not reach " + v);
