// A field name is taken once: the second field replaced the first, with its
// type, and a generated constructor or builder got both.
@Builder
class Box {
    public int size;
    public string label;
    public string size;
}
print("never");
