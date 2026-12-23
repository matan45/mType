import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
// MYT-723: Object's methods on a receiver typed as an array.
class Tile { }
int[] numbers = new int[3];
Tile[] tiles = new Tile[2];
Int[] boxes = [new Int(1)];
int[][] grid = new int[2][4];

print(numbers.toString());
print(tiles.toString());
print(boxes.toString());
print(numbers.equals(numbers));
print(numbers.equals(tiles));
print(tiles.hashCode() == tiles.hashCode());
print(grid.equals(grid));

function text(int[] values): string { return values.toString(); }
print(text(numbers).length());
int[]? maybe = numbers;
print(maybe?.toString());
