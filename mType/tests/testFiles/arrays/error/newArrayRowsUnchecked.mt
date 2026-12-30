// MYT-749 error: a row of an `Int[]?[]` may be null.
import * from "../../lib/primitives/Int.mt";
Int[]?[] rows = new Int[]?[2];
print(rows[0].length);
