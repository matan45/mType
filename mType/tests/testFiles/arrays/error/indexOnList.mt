// A list is read by its methods; this failed when it ran.
import { List } from "../../lib/interfaces/List.mt";
import { ArrayList } from "../../lib/collections/ArrayList.mt";
import { Int } from "../../lib/primitives/Int.mt";
List<Int> list = new ArrayList<Int>();
list.add(3);
print(list[0]);
