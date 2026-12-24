// A constructor and a method called through `super` have room for their locals
// from the start: one that an expression declares, or that the compiler needs
// for a target, does not write over the values the expression has read.
class A {
    public int[] row = [1, 2];
    public constructor(int a) {
        print(a + (k = 5) + a);
        print(k);
        this.row[0] += 4;
        int i = 0;
        this.row[i++] += 4;
        print(this.row[0] + " " + i);
    }
    public function change(int i): int {
        this.row[i++] += 1;
        return this.row[i - 1] + (n = 100) + i + n;
    }
}
class B extends A {
    public constructor() : super(2) {
        int j = 1;
        this.row[j--] *= 3;
        print(this.row[1] + (m = 10) + j + m);
    }
    @Override
    public function change(int i): int { return super.change(i) + 1000; }
}

print(new A(1).change(1));
B b = new B();
int sum = 0;
for (int i = 0; i < 3000; i++) { sum += b.change(1); }
print(sum);
