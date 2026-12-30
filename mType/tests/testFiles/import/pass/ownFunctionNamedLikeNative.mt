// Functions of the program named like natives answer the program's calls, and
// the library it imports keeps calling the natives: `indexOf(string)` made
// String.mt fail to compile, and `substring` ran inside String.substring.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/HashMap.mt";
import { Finder } from "./ownNative/Finder.mt";

function substring(string text, int first, int last): string { return "mine"; }
function hashCode(int x): int { return -1; }
function toUpper(string text): string { return "own"; }

String text = new String("hello world");
print(indexOf("ab"));
print(new Finder().find("abc"));
print(text.indexOf("world"));
print(substring("abc", 0, 1));
print(text.substring(0, 5));
print(hashCode(4));
print(new Int(4).hashCode() == new Int(5).hashCode());
print(toUpper("abc") + " " + text.toUpperCase());

HashMap<String, Int> map = new HashMap<String, Int>();
map.put(new String("k"), 5);
print(map.get(new String("k")));

int sum = 0;
for (int i = 0; i < 3000; i++) { sum = sum + text.indexOf("world") + indexOf("ab"); }
print(sum);
