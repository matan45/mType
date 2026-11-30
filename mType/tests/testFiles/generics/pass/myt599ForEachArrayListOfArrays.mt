// MYT-599: an ArrayList whose element type is an array. ArrayList<T> allocates
// its storage with `new T[capacity]`, so T bound to `Num[]` creates an array of
// arrays at runtime. The for-each must iterate the list, not treat
// `ArrayList<Num[]>` as an array because its name contains `[]`.

import * from "../../lib/collections/ArrayList.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

ArrayList<Num[]> rows = new ArrayList<Num[]>();
Num[] r1 = [new Num(1), new Num(2)];
Num[] r2 = [new Num(3)];
rows.add(r1);
rows.add(r2);
int count = 0;
int sum = 0;
for (Num[] row : rows) {
    count = count + row.length;
    for (int i = 0; i < row.length; i = i + 1) {
        sum = sum + row[i].v;
    }
}
print(rows.size());
print(count);
print(sum);

// Expected output:
// 2
// 3
// 6
