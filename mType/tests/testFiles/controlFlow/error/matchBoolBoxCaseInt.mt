// A Bool is not a number.
import { Bool } from "../../lib/primitives/Bool.mt";

Bool flag = new Bool(true);
match (flag) {
    case 1 -> { print("never"); }
}
