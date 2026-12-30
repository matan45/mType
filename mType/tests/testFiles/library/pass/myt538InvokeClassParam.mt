// MYT-538: Method.invoke of a method with a class-typed parameter, from source
// and from a .mtc (LibraryTestSuite runs both). The .mtc records the declared
// parameter class (MYT-612), so the loaded method's name matches the
// compiled function's.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Tag {
    public string text;

    public constructor(string t) {
        this.text = t;
    }
}

class Labeler {
    public constructor() { }

    public function label(Tag tag): string {
        return "label:" + tag.text;
    }
}

Object[] args = new Object[1];
args[0] = new Tag("x");
print("invoke=" + Class::forName("Labeler").getMethod("label", 1).invoke(new Labeler(), args));

// Expected output:
// invoke=label:x
