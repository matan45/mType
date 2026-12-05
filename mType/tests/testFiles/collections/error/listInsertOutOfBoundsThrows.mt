// Error (MYT-574): List.insert beyond size() throws IndexOutOfBoundsException.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

List<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
xs.insert(2, new Int(5));
print("should not reach");
