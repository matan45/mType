// MYT-743: the generated constructor passes k on, which Base does not take.
class Base {
    protected int k;
    public constructor() {}
}

@AllArgsConstructor
class Child extends Base {
    public int z;
}
