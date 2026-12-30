// `!` of null is neither true nor false. This failed when it ran.
import * from "../../lib/primitives/Bool.mt";

Bool? answer = null;
print(!answer);
