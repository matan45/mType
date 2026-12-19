// MYT-649: only objects were taken out of string slots. A literal null still
// goes into a string variable, field and array element (whether a string may
// be null is a separate decision).
class Holder {
    public string name;
    public constructor() { this.name = "x"; }
}

string s = null;
Holder h = new Holder();
h.name = null;
string[] names = ["a"];
names[0] = null;
print("variable " + (s == null));
print("field " + (h.name == null));
print("element " + (names[0] == null));

// Expected output:
// variable true
// field true
// element true
