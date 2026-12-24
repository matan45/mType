// MYT-738: an Int? that is not checked for null is not an array index.
import * from "../../lib/primitives/Int.mt";
int[] numbers = [1, 2, 3];
Int? maybe = new Int(1);
print(numbers[maybe]);
