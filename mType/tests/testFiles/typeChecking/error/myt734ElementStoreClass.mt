// MYT-734: an int was stored in an array of any class.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Dog { }
Dog[] a = new Dog[1];
a[0] = 5;
