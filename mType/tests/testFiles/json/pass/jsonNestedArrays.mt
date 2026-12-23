// Arrays of arrays are nested JSON arrays, whichever way the script made them,
// and read back as arrays that carry their type.
import * from "../../lib/json/Json.mt";
import * from "../../lib/reflect/Class.mt";

class Item {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Grids {
    public static int[][] shared = [[0]];
    public int[][] ints;
    public float[][][] cube;
    public string[][] words;
    public bool[][] flags;
    public Item[][] items;
    public Object[][] any;
    public constructor() {
        this.ints = new int[2][3];
        this.ints[1][2] = 5;
        this.cube = new float[1][2][2];
        this.cube[0][1][0] = 1.5;
        this.words = new string[2][1];
        this.words[1][0] = "w";
        this.flags = [[true], [false, true], []];
        this.items = new Item[2][1];
        this.items[0][0] = new Item(3);
        this.any = new Object[2][1];
        this.any[1][0] = new Item(8);
    }
}

function sum(int[][] grid): int {
    int total = 0;
    for (int[] row : grid) {
        for (int i = 0; i < row.length; i++) { total = total + row[i]; }
    }
    return total;
}

Grids made = new Grids();
string text = Json::compact(made);
print(text);

Grids read = Json::deserializeAs(text, "Grids");
print(Json::compact(read) == text);
print(read.ints[1][2]);
print(read.cube[0][1][0]);
print(read.words[1][0]);
print(read.flags[1].length);
print(read.items[0][0].n);
print(read.items[1][0] == null);
Object ints = read.ints;
print(ints isClassOf int[][]);
Object row = read.ints[1];
print(row isClassOf int[]);
print(read.cube.getClass().getName());
print(read.items.getClass().getName());
print(read.any.getClass().getName());

// Rows of different lengths and rows that are null.
Grids jagged = Json::deserializeAs("{\"ints\": [[1, 2, 3], null, [4]], \"__static\": {\"shared\": [[5, 6]]}}", "Grids");
print(jagged.ints[0].length + jagged.ints[2][0]);
print(jagged.ints[1] == null);
print(Json::compact(jagged.ints));
print(sum(Grids::shared));

// The array itself as the document, and one row of it.
int[][] top = Json::deserializeAs("[[1, 2], [3, 4]]", "int[][]");
top[0][1] = 20;
print(sum(top));
print(Json::compact(top));
print(Json::compact(new int[2][2]));
int[][] rect = new int[2][2];
rect[1][0] = 7;
print(Json::compact(rect[1]));

int total = 0;
for (int round = 0; round < 3000; round++) {
    top[1][1] = round % 5;
    total = total + sum(top);
}
print(total);

// A large array of this shape is stored sparsely.
int[][] sparse = new int[200][100];
sparse[199][99] = 9;
int[][] sparseRead = Json::deserializeAs(Json::compact(sparse), "int[][]");
print(sparseRead.length + " " + sparseRead[199].length + " " + sparseRead[199][99]);
