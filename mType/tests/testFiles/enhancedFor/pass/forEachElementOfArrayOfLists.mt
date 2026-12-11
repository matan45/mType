// MYT-619, same rule for an indexed source: `lists[0]` is an element of an
// array, but the element is an ArrayList, not an array. Any indexed source
// used to be compiled as an array loop, so this failed at run time with
// "ARRAY_LENGTH_LOCAL: Invalid array type". An element that IS an array
// (`grid[1]`) still takes the array loop.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    ArrayList<Int>[] lists = new ArrayList<Int>[2];
    lists[0] = new ArrayList<Int>();
    lists[0].add(new Int(1));
    lists[0].add(new Int(2));
    lists[1] = new ArrayList<Int>();
    lists[1].add(new Int(30));

    int first = 0;
    for (Int v : lists[0]) {
        first = first + v.getValue();
    }
    print("lists[0]: " + first);

    int second = 0;
    for (Int v : lists[1]) {
        second = second + v.getValue();
    }
    print("lists[1]: " + second);

    int[][] grid = [[1, 2], [3, 4]];
    int row = 0;
    for (int v : grid[1]) {
        row = row + v;
    }
    print("grid[1]: " + row);
}
main();

// Expected output:
// lists[0]: 3
// lists[1]: 30
// grid[1]: 7
