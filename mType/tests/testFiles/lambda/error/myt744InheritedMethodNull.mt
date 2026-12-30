// MYT-744: a lambda answers for every method it stands for.
import * from "../../lib/primitives/Int.mt";
interface Maybe { function get(): Int?; }
interface Sure { function get(): Int; }
interface Both extends Maybe, Sure { }
Both both = () -> null;
