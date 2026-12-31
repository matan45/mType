// MYT-687, MYT-696: two functions wait for each other and the script for none
// of them: the program is not done, and cannot go on.
import { Int } from "../../lib/primitives/Int.mt";

class Both {
    public static Promise<Int>? left = null;
    public static Promise<Int>? right = null;
}

function async left(): Promise<Int> {
    await delay(1);
    Promise<Int>? other = Both::right;
    if (other == null) { return 0; }
    return await other;
}

function async right(): Promise<Int> {
    await delay(1);
    Promise<Int>? other = Both::left;
    if (other == null) { return 0; }
    return await other;
}

Both::left = left();
Both::right = right();
print("script ends");
