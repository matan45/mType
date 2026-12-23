// MYT-718: only the imported module calls getClass().
import * from "myt718/Kinds.mt";

class Widget {
    public constructor() {}
}

print(Kinds::of(new Widget()));
