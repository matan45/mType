// MYT-749 error: a row that may be null goes into an `Int[]?[]` only.
import * from "../../lib/primitives/Int.mt";
function findRow(): Int[]? { return null; }
Int[][] grid = new Int[1][1];
grid[0] = findRow();
