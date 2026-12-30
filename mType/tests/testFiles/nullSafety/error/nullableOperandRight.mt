import { Int } from "../../lib/primitives/Int.mt";
function small(int i, Int? n): bool { return i >= n; }
print(small(1, new Int(1)));
