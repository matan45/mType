// A lambda is a branch of `?:` without parentheses around it.
interface Op { function apply(int a): int; }
interface Op2 { function apply(int a, int b): int; }
interface Task { function run(): void; }
interface Make { function make(int a): Op; }

function choose(bool c): Op {
    return c ? a -> a + 1 : a -> a * 10;
}
print(choose(true).apply(5));
print(choose(false).apply(5));

bool yes = true;
Op op = yes ? (a) -> a - 1 : (a) -> a;
print(op.apply(5));
Op2 sum = !yes ? (a, b) -> a * b : (a, b) -> a + b;
print(sum.apply(3, 4));
Task task = yes ? () -> print("then") : () -> print("else");
task.run();
task = yes ? () -> { print("block"); } : () -> {};
task.run();

// Nested, in the branches and in the body of a lambda.
Op nested = !yes ? a -> 1 : yes ? a -> 2 : a -> 3;
print(nested.apply(0));
Op body = a -> a > 0 ? 1 : a < 0 ? -1 : 0;
print(body.apply(7) + body.apply(-7) + body.apply(0));
Op inBranch = yes ? a -> a > 2 ? 100 : 200 : a -> 300;
print(inBranch.apply(3));
print(inBranch.apply(1));
Make make = yes ? a -> b -> a + b : a -> b -> a - b;
print(make.make(4).apply(2));

// As an argument, beside a variable, and with parentheses as before.
function use(Op o): int { return o.apply(8); }
print(use(yes ? a -> a / 2 : op));
print(use(!yes ? a -> a / 2 : op));
print(use(yes ? (a -> a * 2) : (a -> a * 3)));

// Conditionals that only look like one.
int x = 1;
int y = yes ? (x) : (x + 1);
print(y);
print(yes ? (x > 0) : (x < 0));

match (yes ? 1 : 2) {
    case yes ? 1 : 3 -> print("label");
    default -> print("none");
}
