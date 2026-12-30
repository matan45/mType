// MYT-749: `new Int[]?[2]` has rows that may be null, as the type says.
import * from "../../lib/primitives/Int.mt";
Int[]?[] rows = new Int[]?[2];
print(rows.length + " " + (rows[0] == null));
rows[1] = new Int[3];
Int[]? row = rows[1];
if (row != null) { print(row.length); }
int[]?[] counts = new int[]?[2];
int[] two = [4, 5];
counts[0] = two;
int[]? found = counts[0];
if (found != null) { print(found[1]); }
print(counts[1] == null);
Int?[]?[] both = new Int?[]?[1];
both[0] = new Int?[2];
Int?[]? inner = both[0];
if (inner != null) { print(inner[0] == null); }
int[][]?[] cube = new int[][]?[2];
print(cube[0] == null);
