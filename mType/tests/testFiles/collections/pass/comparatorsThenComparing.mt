// MYT-576: Comparators::thenComparing orders by the first comparator, then by
// the second among elements the first finds equal.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Row {
    public string team;
    public int score;
    constructor(string team, int score) { this.team = team; this.score = score; }
    public function toString(): string { return this.team + ":" + this.score; }
}

ArrayList<Row> rows = new ArrayList<Row>();
rows.add(new Row("red", 3));
rows.add(new Row("blue", 9));
rows.add(new Row("red", 1));
rows.add(new Row("blue", 2));
rows.add(new Row("green", 5));
rows.sort(Comparators::thenComparing<Row>(
    Comparators::comparing<Row, String>(r -> new String(r.team)),
    Comparators::comparing<Row, Int>(r -> new Int(r.score))));
print(rows.toString());

// Expected output:
// [blue:2, blue:9, green:5, red:1, red:3]
