// MYT-720: null does not go into a primitive, `string` included.
class Holder {
    public string name = null;
}

print(new Holder().name);
