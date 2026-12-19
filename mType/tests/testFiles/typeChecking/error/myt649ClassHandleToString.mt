// MYT-649: a Class mirror is not a string (concatenation printed its name through Class.toString()).
import * from "../../lib/reflect/Class.mt";

class Shape {
    public constructor() {}
}

string s = Class::forName("Shape");
print(s);

// Expected error: Type mismatch: cannot assign object to string
