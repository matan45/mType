// Error: an element of an Object[] that is neither an array nor an Iterable.
import * from "../../lib/primitives/Int.mt";

Object[] sources = new Object[1];
sources[0] = new Int(5);
for (Object item : sources[0]) { print("not reached"); }
