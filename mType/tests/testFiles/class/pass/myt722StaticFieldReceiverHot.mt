// MYT-722: the same calls once the loop and the function are compiled.
import * from "../../lib/primitives/String.mt";

class Holder {
    public static string shared = "abc";
    public static int count = 7;
    public static float ratio = 1.5;
    public static bool flag = true;
}

class Heir extends Holder {
}

function sum(int times): int {
    int total = 0;
    for (int i = 0; i < times; i++) {
        total = total + Holder::shared.length() + Heir::shared.length();
    }
    return total;
}

print(sum(20000));
int again = 0;
for (int i = 0; i < 3000; i++) {
    again = again + sum(2);
}
print(again);
