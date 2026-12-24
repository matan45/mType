// A String box is never equal to an int.
import { String } from "../../lib/primitives/String.mt";

String name = new String("2");
switch (name) {
    case 2: print("never"); break;
}
