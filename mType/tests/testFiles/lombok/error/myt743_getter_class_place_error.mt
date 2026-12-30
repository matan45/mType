// MYT-743: the getter of a class annotation overrides a final method; the field says which.
class Base {
    public constructor() {}
    public final function getZ(): int { return 1; }
}

@Getter
class Child extends Base {
    public int z;
}
