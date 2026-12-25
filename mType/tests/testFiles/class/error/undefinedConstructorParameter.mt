// MYT-748 error: the type of a constructor parameter has to exist.
class Holder {
    public constructor(Missing? thing) { print(thing == null); }
}

Holder holder = new Holder(null);
