// MYT-753: only 'case null' matches null.
import { Int } from "../../lib/primitives/Int.mt";
Int? o = 3;
match (o) { case Int? n -> print("int"); default -> print("no"); }
