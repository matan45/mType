// MYT-588: add on an unmodifiable view throws UnsupportedOperationException.
import * from "../../lib/utils/Lists.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> base = new ArrayList<Int>();
List<Int> view = Lists::unmodifiable<Int>(base);
view.add(1);
print("unreachable");

// Expected error: UnsupportedOperationException: UnmodifiableList.add: the list is read-only
