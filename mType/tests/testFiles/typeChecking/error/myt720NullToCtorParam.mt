// MYT-720: null does not go into a primitive, `string` included.
class Holder {
    public constructor(string s) { print(s); }
}

Holder h = new Holder(null);
