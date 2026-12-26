// Arguments the string and random natives refuse: exceptions a script can catch.
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/math/Random.mt";

interface Call { function run(): string; }

function caught(Call call): string {
    try {
        return call.run();
    } catch (IndexOutOfBoundsException e) {
        return "IndexOutOfBoundsException: " + e.getMessage();
    } catch (IllegalArgumentException e) {
        return "IllegalArgumentException: " + e.getMessage();
    }
}
function show(Call call): void {
    string first = caught(call);
    int same = 0;
    for (int i = 0; i < 1500; i++) { if (caught(call) == first) { same = same + 1; } }
    print(same + " " + first);
}
function part(string text, int start, int length): string { return substring(text, start, length); }

String text = new String("hello");
show(() -> part("hello", 1, 3));
show(() -> part("hello", 5, 1) + "|");
show(() -> part("hello", 6, 1));
show(() -> part("hello", -1, 1));
show(() -> part("hello", 1, -1));
show(() -> text.substring(9, 1).getValue());
show(() -> "" + Random::nextInt(3, 3));
show(() -> "" + Random::nextFloat(2.0, 1.0));
print(Random::nextInt(3, 4));
