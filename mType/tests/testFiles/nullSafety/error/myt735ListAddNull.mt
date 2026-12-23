// MYT-735: an interface parameter of a non-null type argument takes no null.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
List<Int> xs = new ArrayList<Int>();
xs.add(null);
