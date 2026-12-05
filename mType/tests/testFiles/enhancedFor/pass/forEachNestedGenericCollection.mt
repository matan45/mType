// MYT-350 (fixed; was a keep-failing canary): nested generic for-each keeps
// the inner element type. The outer for-each over ArrayList<ArrayList<Int>>
// binds `row` as ArrayList<Int>; the inner for-each used to type `v` as Object
// and reject the loop with MT-E2007.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    ArrayList<ArrayList<Int>> matrix = new ArrayList<ArrayList<Int>>();

    ArrayList<Int> row0 = new ArrayList<Int>();
    row0.add(new Int(1));
    row0.add(new Int(2));
    matrix.add(row0);

    ArrayList<Int> row1 = new ArrayList<Int>();
    row1.add(new Int(10));
    row1.add(new Int(20));
    matrix.add(row1);

    int sum = 0;
    for (ArrayList<Int> row : matrix) {
        for (Int v : row) {
            sum = sum + v.getValue();
        }
    }
    print("sum=" + sum);
}

main();

// Expected output (when MYT-350 is fixed):
// sum=33
