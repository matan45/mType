// MYT-743: an error in a generated member names the annotation that asked for it.
class Base {
    private int k;
    public constructor(int k) { this.k = k; }
}

@NoArgsConstructor
class Child extends Base {
    public int z;
}
