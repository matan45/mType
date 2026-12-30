// A String method called on a `string` with a `string` argument, hot enough to
// be compiled: the argument stays a plain string, and reading its field failed.
import * from "../../lib/primitives/String.mt";

class Row {
    public string name;
    public constructor(string name) { this.name = name; }
    public function sameName(Row other): bool { return this.name.equals(other.name); }
    public function before(Row other): bool { return this.name.compareTo(other.name) < 0; }
}

function count(int n): string {
    int same = 0;
    int before = 0;
    int plain = 0;
    Row a = new Row("a");
    Row other = new Row("a");
    Row b = new Row("b");
    for (int i = 0; i < n; i++) {
        if (a.sameName(other) && !a.sameName(b)) { same++; }
        if (a.before(b)) { before++; }
        if (a.name.equals("a")) { plain++; }
    }
    return same + " " + before + " " + plain;
}

print(count(20));
print(count(3000));
