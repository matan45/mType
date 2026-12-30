// MYT-718: a written import still works, and two spellings of one file are
// one library.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/../reflect/Class.mt";

class Widget {
    public constructor() {}
}

print(new Widget().getClass().getName());
print(Class::forName("Widget") == new Widget().getClass());
