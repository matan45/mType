// MYT-611: `==` on two value objects compares their fields (equals) in
// JIT-compiled code, as in the interpreter; Int boxes are value objects too.
// The JIT's equality helper returned false for both.
import * from "../../lib/primitives/Int.mt";

value class Pair {
    public int a;
    public int b;
    public constructor(int a, int b) { this.a = a; this.b = b; }
}

function samePair(Pair p, Pair q): bool {
    return p == q;
}

function sameValue(Object p, Object q): bool {
    return p == q;
}

Pair one = new Pair(1, 2);
Pair twin = new Pair(1, 2);
Pair other = new Pair(1, 3);
int twins = 0;
int others = 0;
int boxes = 0;
int boxesDiffer = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (samePair(one, twin)) { twins = twins + 1; }
    if (samePair(one, other)) { others = others + 1; }
    if (sameValue(new Int(7), new Int(7))) { boxes = boxes + 1; }
    if (sameValue(new Int(7), new Int(8))) { boxesDiffer = boxesDiffer + 1; }
}
print(twins);
print(others);
print(boxes);
print(boxesDiffer);

// Expected output:
// 300
// 0
// 300
// 0
