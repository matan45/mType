// MYT-748 error: the element type of an array field has to exist.
class Holder {
    public Missing[]? things;
    public constructor() { }
}

print(new Holder().things == null);
