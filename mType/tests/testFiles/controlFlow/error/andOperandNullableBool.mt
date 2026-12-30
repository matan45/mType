// An operand of && is read, so it must not be null. This failed when it ran.
import * from "../../lib/primitives/Bool.mt";

class Door {
    public Bool? open = null;
    public constructor() { }
}

Door door = new Door();
bool near = true;
print(near && door.open);
