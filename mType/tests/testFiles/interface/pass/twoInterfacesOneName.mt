// MYT-750: two interfaces may ask for one name with different types; the class
// has a method for each. The first overload used to answer for both.
interface I1 { function process(int x): string; }
interface I2 { function process(string x): string; }

class Both implements I1, I2 {
    public constructor() { }
    @Override public function process(int x): string { return "int " + x; }
    @Override public function process(string x): string { return "string " + x; }
}

Both both = new Both();
I1 one = both;
I2 two = both;
print(both.process(1) + ", " + both.process("a"));
print(one.process(2) + ", " + two.process("b"));

// Expected output:
// int 1, string a
// int 2, string b
