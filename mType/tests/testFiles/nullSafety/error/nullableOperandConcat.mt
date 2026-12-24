import { String } from "../../lib/primitives/String.mt";
function mark(String? s): String { return s + "!"; }
print(mark(new String("a")));
