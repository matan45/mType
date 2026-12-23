// MYT-723: Object's methods on a lambda answer for the lambda itself. They ran
// its body: `Object o = task; o.toString()` gave the body's result.
interface Mapper { function apply(int x): int; }
interface Task { function run(): int; }
interface Shown { function toString(): string; }

Mapper mapper = x -> x + 1;
Task task = () -> 1;
Object asObject = task;

print(mapper.toString());
print(task.toString());
print(asObject.toString() == "" + task);
print(task.equals(task));
print(asObject.equals(task));
print(task.equals(mapper));
print(task.hashCode() == asObject.hashCode());
print(task.run() + mapper.apply(1));

// An interface's own toString() is the lambda's body.
Shown shown = () -> "body";
print(shown.toString());

function <T> showAny(T value): string { return value.toString(); }
function <T extends Shown> showBound(T value): string { return value.toString(); }
print(showAny<Task>(task));
print(showBound<Shown>(shown));

class Cell<T> {
    private T value;
    public constructor(T value) { this.value = value; }
    public function holds(T other): bool { return this.value.equals(other); }
}
Cell<Task> cell = new Cell<Task>(task);
print(cell.holds(task));
print(cell.holds(() -> 1));
