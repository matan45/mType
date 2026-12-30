import * from "../../lib/reflect/Class.mt";

class Tag { }

class Box {
    public int n;

    public constructor() {
        this.n = 0;
    }
}

Box box = new Box();
try {
    Class::forName("Box").getField("n").set(box, new Tag());
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Cannot set field Box.n of type int to Tag
}
print(box.n);                // 0: unchanged
