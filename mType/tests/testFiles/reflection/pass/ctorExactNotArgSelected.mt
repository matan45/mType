// MYT-551: Constructor.newInstance runs the constructor its mirror denotes.
// It used to choose again from the arguments, and for two constructors
// taking one object it took the first one declared (Label). An argument
// that does not fit the chosen constructor is refused before it runs.
import * from "../../lib/reflect/Class.mt";

class Label {
    public constructor() { }
}

class Tag {
    public constructor() { }
}

class Pick {
    public string chosen;

    public constructor(Label l) {
        this.chosen = "Label";
    }

    public constructor(Tag t) {
        this.chosen = "Tag";
    }
}

Class[] tagType = [Class::forName("Tag")];
Constructor byTag = Class::forName("Pick").getConstructor(tagType);
Object[] arg = new Object[1];
arg[0] = new Tag();
Pick p = (Pick) byTag.newInstance(arg);
print("chosen: " + p.chosen);

arg[0] = new Label();
try {
    Object never = byTag.newInstance(arg);
    print("FAIL: built " + never);
} catch (IllegalArgumentException e) {
    print(e.getMessage());
}

// Expected output:
// chosen: Tag
// Argument 1 of new Pick(Tag): expected Tag, got Label
