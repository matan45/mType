// MYT-551: exact construction in a hot loop gives the same answers in both
// tiers (20000 iterations reach OSR): each same-arity constructor runs
// itself, and a closed generic's constructor keeps its type arguments.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Cell {
    public int v;

    public constructor(int v) {
        this.v = v;
    }

    public constructor(string s) {
        this.v = 1000;
    }
}

class Wrap<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Class cell = Class::forName("Cell");
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
Constructor byInt = cell.getConstructor(intType);
Constructor byString = cell.getConstructor(stringType);
Class closed = Class::forName("Wrap<Int>");
Constructor wrapCtor = closed.getConstructor(1);

Object[] number = new Object[1];
Object[] text = new Object[1];
text[0] = new String("t");
Object[] boxed = new Object[1];
boxed[0] = new Int(1);
int sum = 0;
int closedCount = 0;
for (int i = 0; i < 20000; i = i + 1) {
    number[0] = new Int(i % 10);
    Cell c = (Cell) byInt.newInstance(number);
    if (i % 4 == 0) {
        c = (Cell) byString.newInstance(text);
    }
    sum = sum + c.v;
    if (i % 100 == 0 && wrapCtor.newInstance(boxed).getClass() == closed) {
        closedCount = closedCount + 1;
    }
}
print("sum: " + sum);
print("closed: " + closedCount);

// Expected output:
// sum: 5070000
// closed: 200
