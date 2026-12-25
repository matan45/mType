// MYT-748 error: the type of a static field has to exist.
class Holder {
    public static Missing? shared = null;
}

print("no holder made");
