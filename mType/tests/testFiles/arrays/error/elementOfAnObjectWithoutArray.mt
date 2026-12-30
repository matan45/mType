// Error: an element of an Object that holds no array, which nothing catches.
import * from "../../lib/primitives/Int.mt";

Object five = new Int(5);
print(five[0]);
