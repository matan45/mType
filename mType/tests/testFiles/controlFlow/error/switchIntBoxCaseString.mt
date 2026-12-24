// A label must be comparable with the value, as for `==`: an Int holds no string.
import { Int } from "../../lib/primitives/Int.mt";

Int count = new Int(2);
switch (count) {
    case 2: print("two"); break;
    case "two": print("never"); break;
}
