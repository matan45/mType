// MYT-612: a field of a value object that is a temporary (a call result, a
// `new`, a cast) cannot be assigned: there is nowhere to store the changed
// copy (C# error CS1612). It compiled and did nothing.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

function make(): P { return new P(1); }

make().x = 5;
print("unreachable");
