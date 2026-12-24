// MYT-738: an Int used as an array index or an array size is unboxed. The
// address of the box was used as the number.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

class Cell
{
    public int value = 1;

    public constructor() {}
}

value class Point
{
    public int x = 0;

    public constructor() {}

    public function move(int by): void
    {
        this.x = this.x + by;
    }
}

class Box<T>
{
    private T content;

    public constructor(T content)
    {
        this.content = content;
    }

    public function get(): T
    {
        return this.content;
    }
}

int[] numbers = [0, 10, 20, 30, 40];
Int two = new Int(2);

// Read, store, compound store, increment.
print(numbers[two]);
numbers[two] = 7;
numbers[two] += 1;
numbers[two]++;
print(numbers[2]);
print(numbers[two]--);

// The index is a call result, a generic call result, an operator result.
ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(3));
print(numbers[list.get(0)]);
print(numbers[new Box<Int>(new Int(4)).get()]);
print(numbers[two + 1]);

// Sizes, of one and of two dimensions.
print((new int[two]).length);
int[][] grid = new int[two][new Int(3)];
grid[1][two] = 5;
print(grid[1][2] + " " + grid.length + " " + grid[0].length);

// Fields and methods of an element.
Cell[] cells = new Cell[3];
cells[two] = new Cell();
cells[two].value = 9;
cells[two].value++;
print(cells[two].value);
int stored = (cells[two].value = 12);
print(stored + " " + cells[2].value);
Point[] points = new Point[3];
points[two] = new Point();
points[two].move(6);
print(points[2].x);

// A checked Int? is an Int.
Int? maybe = new Int(1);
if (maybe != null)
{
    print(numbers[maybe]);
}

// The same in a compiled function and a compiled loop.
function at(Int i): int
{
    return numbers[i];
}

int sum = 0;
for (int i = 0; i < 1000; i++)
{
    Int k = new Int(i % 5);
    sum = sum + at(k) + numbers[k];
}
print(sum);
