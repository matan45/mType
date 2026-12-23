// MYT-726: the same answers from compiled code, with heap and stack objects.
class Named {
    public string name;
    public constructor(string name) { this.name = name; }
}
class Key extends Named {
    public string kind;
    public constructor(string name, string kind): super(name) { this.kind = kind; }
}
class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}
class Text extends Point {
    public string text;
    public constructor(int x, string text): super(x) { this.text = text; }
}

function wrong(Object a, Object same, Object other): int {
    int bad = 0;
    if (!a.equals(same)) { bad = bad + 1; }
    if (a.hashCode() != same.hashCode()) { bad = bad + 1; }
    if (a.equals(other)) { bad = bad + 1; }
    return bad;
}

int bad = 0;
Key k1 = new Key("a", "k");
Key k2 = new Key("a", "k");
Key k3 = new Key("b", "k");
for (int i = 0; i < 20000; i++) {
    bad = bad + wrong(k1, k2, k3);
    bad = bad + wrong(new Text(i, "a"), new Text(i, "a"), new Text(i, "b"));
    Text local = new Text(1, "x");
    if (local.equals(new Text(1, "y"))) { bad = bad + 1; }
}
print(bad);
