// Compiled, and failed with "LT requires numeric operands" when it ran.
import * from "../../lib/primitives/String.mt";
bool less = "ab".getValue() < 1;
print(less);
