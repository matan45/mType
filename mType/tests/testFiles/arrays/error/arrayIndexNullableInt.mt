// MYT-738: an Int? that is not checked for null is not an array index.
import * from "../../lib/primitives/Int.mt";
int[] numbers = [1, 2, 3];
function find(): Int? { return new Int(1); }
Int? maybe = find();
print(numbers[maybe]);
