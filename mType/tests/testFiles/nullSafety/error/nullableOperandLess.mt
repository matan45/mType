import { Int } from "../../lib/primitives/Int.mt";
function small(Int? n): bool { return n < 2; }
print(small(new Int(1)));
