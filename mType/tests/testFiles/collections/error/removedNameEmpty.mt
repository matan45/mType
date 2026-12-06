// MYT-583: the breaking release removed empty(); isEmpty() is the one name.
// What a script author sees when calling the removed name on a collection.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
print(xs.empty());

// Expected error: Instance method 'empty' not found in class 'ArrayList'
