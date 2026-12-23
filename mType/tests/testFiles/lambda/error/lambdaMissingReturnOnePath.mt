// `op.apply(1)` gave null for an int.
interface Op { function apply(int x): int; }
Op op = x -> { if (x > 3) { return 1; } };
print(op.apply(1));
