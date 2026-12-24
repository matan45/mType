// MYT-745: a lambda call tells Object's methods from the lambda's own by name.
interface Op { function apply(int x): int; }
interface Named { function toStringOf(Object o): string; }
Op twice = x -> x * 2;
Op thrice = x -> x * 3;
Named naming = o -> "n:" + (o == null);
int t = 0; int same = 0; int texts = 0;
for (int i = 0; i < 5000; i++) {
    Op op = i % 2 == 0 ? twice : thrice;
    t = t + op.apply(i);
    if (op.equals(twice)) { same = same + 1; }
    if (op.hashCode() == op.hashCode()) { same = same + 1; }
    if (op.toString() == op.toString()) { texts = texts + 1; }
    if (naming.toStringOf(op) == "n:false") { texts = texts + 1; }
}
print(t + " " + same + " " + texts);
