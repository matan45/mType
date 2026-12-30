// The body of a lambda may be an assignment, plain or compound. It is the value
// of the lambda for an interface that returns one.

interface Change { function apply(int by): void; }
interface Update { function apply(int by): int; }
interface Join { function apply(string part): string; }
interface Scale { function apply(int by): float; }
interface Adder { function add(int b): int; }
interface Curried { function with(int a): Adder; }

int total = 10;
Change plain = by -> total = by;
plain.apply(3);
print(total);
Change change = by -> total += by;
change.apply(4);
print(total);
Update update = by -> total *= by;
print(update.apply(5) + " " + total);
Update chained = (by) -> total = total - by;
print(chained.apply(1) + " " + total);

string text = "a";
Join join = part -> text += part;
print(join.apply("b") + join.apply("c") + " " + text);

float ratio = 1.5;
Scale scale = by -> ratio = by;
print(scale.apply(3));
Change divide = by -> ratio /= by;
divide.apply(2);
print(ratio);

// A field, an element, a static field; the target is evaluated once.
class Account {
    public int balance = 100;
    public static int opened = 0;
    public int[] history = [0, 0, 0];
    public function deposit(): Update { return by -> this.balance += by; }
    public function bare(): Update { return by -> balance -= by; }
    public function log(int slot): Update { return by -> history[slot] = by; }
    public function open(): Change { return by -> Account::opened += by; }
}
class Savings extends Account {
    public function bonus(): Update { return by -> super.balance += by * 2; }
}
Savings account = new Savings();
print(account.deposit().apply(5) + " " + account.bare().apply(1) + " " + account.bonus().apply(10));
print(account.log(1).apply(7) + " " + account.history[1]);
account.open().apply(2);
print(Account::opened);

int[] row = [1, 2, 3];
int reads = 0;
function index(): int { reads++; return 1; }
Update element = by -> row[index()] += by;
print(element.apply(10) + " " + row[1] + " " + reads);

// As an argument, with others after it, in parentheses and in a conditional.
function twice(Update u, int by): int { u.apply(by); return u.apply(by); }
total = 0;
print(twice(by -> total += by, 6) + " " + twice((by -> total -= by), 1));
Update picked = total > 5 ? (by -> total = by) : (by -> total = -by);
print(picked.apply(3) + " " + total);

// A lambda body that is a lambda, and one that assigns twice.
Curried curried = a -> b -> a * b;
print(curried.with(6).add(7));
int first = 0;
Update both = by -> first = total = by;
print(both.apply(8) + " " + first + " " + total);

// Its own parameter.
Update clamp = by -> by = by > 10 ? 10 : by;
print(clamp.apply(50) + " " + clamp.apply(5));

function hot(int times): int {
    int[] sum = [0];
    Change add = by -> sum[0] += by;
    for (int i = 0; i < times; i++) { add.apply(i % 5); }
    return sum[0];
}
print(hot(20000));
int counter = 0;
Update count = by -> counter += by;
for (int i = 0; i < 20000; i++) { count.apply(i % 3); }
print(counter);

// A captured local variable is shared with the lambda, as with a block body.
function captured(): int {
    int sum = 1;
    Update add = by -> sum += by;
    add.apply(4);
    sum *= 10;
    return add.apply(2);
}
print(captured());
