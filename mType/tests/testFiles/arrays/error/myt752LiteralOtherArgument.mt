// MYT-752 (4): an ArrayList<String> is no List<Int>.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";

ArrayList<String> names = new ArrayList<String>();
List<Int>[] lists = [names];
