// MYT-630 item 4: the list factory subList uses is protected.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> list = new ArrayList<Int>();
print(list.newEmptyList().size());
