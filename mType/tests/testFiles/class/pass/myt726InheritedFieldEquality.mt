// MYT-726: the default equals and hashCode cover the fields an object inherits.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Named {
    public string name;
    public constructor(string name) { this.name = name; }
}

class City extends Named {
    public string country;
    public constructor(string name, string country): super(name) { this.country = country; }
}

class Capital extends City {
    public float area;
    public constructor(string name, string country, float area): super(name, country) { this.area = area; }
}

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

class LabelBox extends Box<Int> {
    public string label;
    public constructor(Int item, string label): super(item) { this.label = label; }
}

class Account {
    private string secret;
    public constructor(string secret) { this.secret = secret; }
}

class Savings extends Account {
    public string bank;
    public constructor(string secret, string bank): super(secret) { this.bank = bank; }
}

class Row {
    public int[] cells;
    public Named? owner;
    public constructor(int[] cells) { this.cells = cells; this.owner = null; }
}

class MarkedRow extends Row {
    public string mark;
    public constructor(int[] cells, string mark): super(cells) { this.mark = mark; }
}

function marked(int[] cells, Named? owner, string mark): MarkedRow {
    MarkedRow row = new MarkedRow(cells, mark);
    row.owner = owner;
    return row;
}

class AppException extends RuntimeException {
    public constructor(string message): super(message) { }
}

function check(string what, Object a, Object b): void {
    bool equal = a.equals(b);
    print(what + ": " + equal + " " + b.equals(a) + (equal ? " hash " + (a.hashCode() == b.hashCode()) : ""));
}

check("one level, same", new City("Rome", "IT"), new City("Rome", "IT"));
check("one level, parent field differs", new City("Rome", "IT"), new City("Pisa", "IT"));
check("one level, own field differs", new City("Rome", "IT"), new City("Rome", "US"));
check("two levels, same", new Capital("Rome", "IT", 1.5), new Capital("Rome", "IT", 1.5));
check("two levels, top differs", new Capital("Rome", "IT", 1.5), new Capital("Bari", "IT", 1.5));
check("two levels, middle differs", new Capital("Rome", "IT", 1.5), new Capital("Rome", "US", 1.5));
check("generic parent, same", new LabelBox(1, "a"), new LabelBox(1, "a"));
check("generic parent, differs", new LabelBox(1, "a"), new LabelBox(2, "a"));
check("private field, same", new Savings("s1", "b"), new Savings("s1", "b"));
check("private field, differs", new Savings("s1", "b"), new Savings("s2", "b"));

int[] cells = [1, 2];
int[] otherCells = [1, 2];
check("array and null, same", marked(cells, null, "m"), marked(cells, null, "m"));
check("array differs", marked(cells, null, "m"), marked(otherCells, null, "m"));
check("null against object", marked(cells, null, "m"), marked(cells, new Named("n"), "m"));
check("nested object, same", marked(cells, new City("Rome", "IT"), "m"), marked(cells, new City("Rome", "IT"), "m"));
check("nested object, its parent field differs", marked(cells, new City("Rome", "IT"), "m"), marked(cells, new City("Pisa", "IT"), "m"));

check("exceptions", new AppException("a"), new AppException("b"));
AppException e = new AppException("a");
check("same exception", e, e);
