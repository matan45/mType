// Error: MYT-656 - getGenericSuperclass() returns Class? (Object and an
// interface have none): it does not go into a non-null Class unchecked.
import * from "../../lib/reflect/Class.mt";

class Item {
    public constructor() {
    }
}

Class parent = Class::forName("Item").getGenericSuperclass();
print("unreachable: " + parent.getName());
