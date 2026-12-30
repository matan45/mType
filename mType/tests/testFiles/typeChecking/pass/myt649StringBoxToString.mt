// MYT-649: a String box goes into every kind of string slot, and the slot
// holds the string. A field, an array element and a method argument used to
// keep the box (`== "hello"` was false).
import * from "../../lib/primitives/String.mt";

class Holder {
    public string name;
    public static string shared = "";
    public constructor() { this.name = ""; }
    public function adopt(String b): void { name = b; }
}

class Greeter {
    public constructor() {}
    public function describe(string s): string { return s + ":" + s.length(); }
    public static function shout(string s): string { return s + "!"; }
}

String boxed = "hello";

string declared = boxed;
print("declaration " + (declared == "hello") + " " + declared.length());

string reassigned = "x";
reassigned = boxed;
print("reassignment " + (reassigned == "hello"));

Holder h = new Holder();
h.name = boxed;
print("field " + (h.name == "hello") + " " + h.name.length());
h.name = "";
h.adopt(boxed);
print("unqualified field " + (h.name == "hello"));
Holder::shared = boxed;
string copied = Holder::shared;
print("static field " + (copied == "hello"));

string[] names = ["a", "b"];
names[1] = boxed;
print("element " + (names[1] == "hello") + " " + names[1].length());

Greeter g = new Greeter();
print("method " + g.describe(boxed));
print("static " + Greeter::shout(boxed));

string cast = (string) boxed;
print("cast " + (cast == "hello"));

// Hot loop: the JIT (and OSR) run the same unboxing stores and calls.
int matches = 0;
for (int i = 0; i < 3000; i++) {
    h.name = boxed;
    names[0] = boxed;
    if (h.name == "hello" && names[0] == "hello" && g.describe(boxed) == "hello:5") {
        matches = matches + 1;
    }
}
print("hot " + matches);

// Expected output:
// declaration true 5
// reassignment true
// field true 5
// unqualified field true
// static field true
// element true 5
// method hello:5
// static hello!
// cast true
// hot 3000
