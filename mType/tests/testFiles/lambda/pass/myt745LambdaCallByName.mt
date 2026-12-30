// MYT-745: a lambda call tells Object's methods from the lambda's own by name.
interface Op { function apply(int x): int; }
interface Named { function toStringOf(Object o): string; }

class Tally {
    public int sum = 0;
    public int same = 0;
    public int texts = 0;
    public constructor() { }
}

// In a function of its own, which is compiled. A loop beside the lambdas below
// shares its frame with them and is not.
function run(Op even, Op odd, Named naming, int rounds): Tally {
    Tally tally = new Tally();
    for (int i = 0; i < rounds; i++) {
        Op op = i % 2 == 0 ? even : odd;
        tally.sum = tally.sum + op.apply(i);
        if (op.equals(even)) { tally.same = tally.same + 1; }
        if (op.hashCode() == op.hashCode()) { tally.same = tally.same + 1; }
        if (op.toString() == op.toString()) { tally.texts = tally.texts + 1; }
        if (naming.toStringOf(op) == "n:false") { tally.texts = tally.texts + 1; }
    }
    return tally;
}

Op twice = x -> x * 2;
Op thrice = x -> x * 3;
Named naming = o -> "n:" + (o == null);

// One long call compiles the loop, many short ones the function.
Tally tally = run(twice, thrice, naming, 5000);
print(tally.sum + " " + tally.same + " " + tally.texts);
int calls = 0;
for (int i = 0; i < 300; i++) { calls = calls + run(twice, thrice, naming, 4).texts; }
print(calls);
