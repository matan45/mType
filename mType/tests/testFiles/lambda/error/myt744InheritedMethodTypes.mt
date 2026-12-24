// MYT-744: a lambda answers for every method it stands for.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
interface Num { function get(): Int; }
interface Text { function get(): String; }
interface Both extends Num, Text { }
Both both = () -> 1;
