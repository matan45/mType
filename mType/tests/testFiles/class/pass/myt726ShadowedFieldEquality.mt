// MYT-726: a field a subclass redeclares is a second field; the default equals
// and hashCode compare both.
class Base {
    public string tag = "base";
    public constructor() { }
}

class Child extends Base {
    public string tag = "child";
    public constructor(string mine, string parents): super() {
        this.tag = mine;
        super.tag = parents;
    }
    public function text(): string { return this.tag + "/" + super.tag; }
}

function check(string what, Child a, Child b): void {
    print(what + ": " + a.text() + " " + b.text() + " " + a.equals(b) + " " + (a.hashCode() == b.hashCode()));
}

check("same", new Child("x", "y"), new Child("x", "y"));
check("own differs", new Child("x", "y"), new Child("z", "y"));
check("parent's differs", new Child("x", "y"), new Child("x", "z"));
check("swapped", new Child("x", "y"), new Child("y", "x"));
