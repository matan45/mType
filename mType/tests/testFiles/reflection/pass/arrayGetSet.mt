// MYT-557: Array::set converts the value as Field.set does and Array::get
// reads it back: an Int into int[], an int into float[] (widened), a raw int
// into Int[] (boxed) and Object[], a lambda into a functional-interface
// array, null into an object array, String boxes into a 40-element string[].
// On a rectangular int[][], getLength and get give the rows, which are views:
// a write through a row changes the array. A nested object array takes a new
// row of its element type.
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface IntOp {
    function apply(int x): int;
}

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Num {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

Object[] raw = new Object[1];
int[] five = [5];
raw[0] = Array::get(five, 0);  // a raw int

int[] ints = new int[3];
Array::set(ints, 0, new Int(41));
print("Int -> int: " + ints[0] + " get=" + Array::get(ints, 0));

float[] floats = new float[2];
Array::set(floats, 1, raw[0]);
print("int -> float: " + (floats[1] == 5.0));

Int[] boxes = new Int[2];
Array::set(boxes, 0, raw[0]);
print("int -> Int: " + boxes[0].getValue());

Object[] things = new Object[2];
Array::set(things, 1, raw[0]);
print("int -> Object: " + things[1]);

IntOp[] ops = new IntOp[1];
IntOp triple = x -> x * 3;
Array::set(ops, 0, triple);
print("lambda -> IntOp: " + ops[0].apply(4));

Animal[] pets = new Animal[2];
pets[0] = new Animal("cat");
Array::set(pets, 0, null);
print("null -> Animal: " + (pets[0] == null));

string[] words = new string[40];
for (int i = 0; i < 40; i = i + 1) {
    Array::set(words, i, new String("w" + i));
}
print("string[40]: " + words[0] + " " + words[39] + " get=" + Array::get(words, 39));

int[][] grid = new int[2][3];
grid[1][2] = 7;
Object row = Array::get(grid, 1);
print("grid: length=" + Array::getLength(grid) + " row " + row.getClass().getName() + " length=" +
      Array::getLength(row) + " [2]=" + Array::get(row, 2));
Array::set(row, 0, new Int(9));
print("through the row: " + grid[1][0]);

Num[][] nested = new Num[2][2];
Num[] replacement = new Num[3];
replacement[2] = new Num(8);
Array::set(nested, 0, replacement);
print("new row: length=" + nested[0].length + " [2]=" + nested[0][2].v);

// Expected output:
// Int -> int: 41 get=41
// int -> float: true
// int -> Int: 5
// int -> Object: 5
// lambda -> IntOp: 12
// null -> Animal: true
// string[40]: w0 w39 get=w39
// grid: length=2 row int[] length=3 [2]=7
// through the row: 9
// new row: length=3 [2]=8
