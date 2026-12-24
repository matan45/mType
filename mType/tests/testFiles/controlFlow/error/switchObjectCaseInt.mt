// An Object cannot be compared with a primitive (`o == 2` is an error too): the
// label never matched. Cast the value, or write `case Int i` in a match.
import { Int } from "../../lib/primitives/Int.mt";

Object value = new Int(2);
switch (value) {
    case 2: print("never"); break;
    default: print("other");
}
