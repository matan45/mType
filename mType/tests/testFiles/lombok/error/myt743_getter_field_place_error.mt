// MYT-743: a field's own annotation is the place, not the class's.
class Base {
    public constructor() {}
    public function getZ(): string { return "a"; }
}

@ToString
class Child extends Base {
    public int y;
    @Getter
    public int z;
}
