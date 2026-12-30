// MYT-650: with lib/Object.mt imported, its bytecode methods are found by the
// same lookup (now an index) and run instead of the native ones.
import * from "../../lib/Object.mt";

class Plain {
    public string label;
    public constructor(string label) { this.label = label; }
}

Plain a = new Plain("a");
print(a.toString());
print(a.hashCode());
print(a.equals(a));
int zeros = 0;
for (int i = 0; i < 3000; i++) {
    if (a.hashCode() == 0) { zeros = zeros + 1; }
}
print("zeros " + zeros);
