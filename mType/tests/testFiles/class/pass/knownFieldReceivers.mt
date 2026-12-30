// Every kind of receiver a field may be read and written through.
interface Named { function name(): string; }

class Base {
    public static int total = 7;
    public int count = 1;
    public constructor() {}
}

class Child extends Base implements Named {
    public Base other = new Base();
    public constructor(): super() {}
    public function name(): string { return "child"; }
    public function up(): int { return super.count; }
}

class Bag<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

function <T extends Base> read(T item): int { item.count = item.count + 1; return item.count; }
function <T> size(T items): int { return items.length; }

Child c = new Child();
c.count = 5;
c.count++;
// An object reads the static fields of its class.
c.total = c.total + 1;
print(c.count + " " + c.up() + " " + c.total + " " + Child::total + " " + Base::total);
c.other.count += 2;
print(c.other.count + " " + read<Child>(c) + " " + new Child().other.count);
Child[] row = [c];
row[0].count = 9;
print(row[0].count + " " + row.length + " " + size<Child[]>(row));
Bag<Child> bag = new Bag<Child>(c);
print(bag.item.count + " " + bag.item.other.count);
Child? none = null;
print(none?.count);
Object numbers = [1, 2, 3];
print(numbers.length);
