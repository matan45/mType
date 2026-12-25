// MYT-743: as uncaughtDivision, for an operator that does not take the values.
// The compiler does not know the types of the operands of `<` (see Held.mt).
import * from "../../lib/primitives/String.mt";
import * from "../../numerics/support/Held.mt";

function first(String a, String b): bool {
    return keep<String>(a).as(new Same<String>()).get() < keep<String>(b).as(new Same<String>()).get();
}
function largest(int[] numbers, String a, String b): int {
    int largest = 0;
    for (int i = 0; i < numbers.length; i++) {
        if (numbers[i] > largest) { largest = numbers[i]; }
    }
    if (largest > 50 && first(a, b)) { return 0; }
    return largest;
}
String a = new String("a");
String b = new String("b");
int[] numbers = new int[10];
for (int i = 0; i < 200; i++) { numbers[i % 10] = i % 50; largest(numbers, a, b); }
numbers[3] = 99;
print(largest(numbers, a, b));
