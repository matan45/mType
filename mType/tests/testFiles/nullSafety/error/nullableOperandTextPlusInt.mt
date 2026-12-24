import { String } from "../../lib/primitives/String.mt";
function mark(String? s): string { return s + 1; }
print(mark(new String("a")));
