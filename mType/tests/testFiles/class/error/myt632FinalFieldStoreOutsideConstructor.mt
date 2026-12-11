// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. A store anywhere else is a compile error
// (the default tiers used to store it; only --no-jit refused it at run time).
class Box {
    public final int count;
    public constructor() { this.count = 1; }
}
Box b = new Box();
b.count = 5;
print(b.count);
