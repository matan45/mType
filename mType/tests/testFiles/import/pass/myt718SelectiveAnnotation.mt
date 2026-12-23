// MYT-718: an annotation can be listed in a selective import, whether or not
// its file was imported before.
import { Marked } from "myt718/Annotations.mt";
import { Marked, Tagged } from "myt718/Annotations.mt";

@Marked(level = 2)
class Uses {
    public constructor() {}
}

print(new Tagged().name());
