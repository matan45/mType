// Generated equals, hashCode and toString of primitive fields need no import of
// the box classes: equals on a string field failed with "class not found".
@EqualsAndHashCode
@ToString
class Entry {
    public string name;
    public float weight;
    public bool open;
    public int count;
    public constructor(string name, float weight, bool open, int count) {
        this.name = name;
        this.weight = weight;
        this.open = open;
        this.count = count;
    }
}
class Plain {
    public string name;
    public float weight;
    public constructor(string name, float weight) { this.name = name; this.weight = weight; }
}
value class Tag {
    public string name;
    public bool on;
    public constructor(string name, bool on) { this.name = name; this.on = on; }
}

Entry a = new Entry("a", 1.5, true, 3);
Entry b = new Entry("a", 1.5, true, 3);
print(a.equals(b));
print(a.equals(new Entry("b", 1.5, true, 3)) + " " + a.equals(new Entry("a", 2.5, true, 3)) + " " +
      a.equals(new Entry("a", 1.5, false, 3)) + " " + a.equals(new Entry("a", 1.5, true, 4)));
// The hash the box classes give: hashes written down by earlier versions hold.
print(a.hashCode());
print(a.hashCode() == b.hashCode());
print(a.toString());
print(new Plain("p", 0.5).equals(new Plain("p", 0.5)));
print(new Plain("p", 0.5).hashCode() == new Plain("p", 0.5).hashCode());
print(new Tag("t", true).equals(new Tag("t", true)) + " " + new Tag("t", true).equals(new Tag("t", false)));

int right = 0;
for (int i = 0; i < 3000; i++) {
    Entry c = new Entry("a", 1.5, true, i);
    if (c.equals(new Entry("a", 1.5, true, i)) && !c.equals(new Entry("z", 1.5, true, i))) { right++; }
    if (c.hashCode() == new Entry("a", 1.5, true, i).hashCode()) { right++; }
}
print(right);
