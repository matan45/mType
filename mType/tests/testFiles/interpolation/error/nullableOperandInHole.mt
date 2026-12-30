// The `+` inside a hole is one of the script: it keeps its null check.
import { Int } from "../../lib/primitives/Int.mt";

Int? n = null;
if (1 > 2) { n = new Int(1); }
print($"{n + 1}");
