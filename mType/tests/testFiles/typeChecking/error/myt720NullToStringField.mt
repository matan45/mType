// MYT-720: null does not go into a primitive, `string` included.
class Holder {
    public string name = "x";
}

Holder h = new Holder();
h.name = null;
print(h.name);
