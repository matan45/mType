// MYT-588: Arrays::asList returns a new, modifiable ArrayList holding the
// elements (a copy: a later change to the array does not show).
import * from "../../lib/utils/Arrays.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] names = ["ann", "bo"];
List<String> list = Arrays::asList<String>(names);
list.add("cy");
names[0] = "zed";
print(list.toString() + " size " + list.size());

// Expected output:
// [ann, bo, cy] size 3
