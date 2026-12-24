// MYT-743: the generated builder calls a private constructor.
@Builder
class Part {
    public int z;
    private constructor(int z) { this.z = z; }
}

print(Part::builder().z(4).build().z);
