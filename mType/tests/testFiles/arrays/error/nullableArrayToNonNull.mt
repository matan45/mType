// MYT-749 error: an `Int?[]` may hold null, so it is no `Int[]`.
import * from "../../lib/primitives/Int.mt";
Int?[] a = [new Int(1)];
Int[] b = a;
