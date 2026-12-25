// MYT-748 error: the type of a field has to exist.
class Holder {
    public Missing? thing;
    public constructor() { }
}

print(new Holder().thing == null);
