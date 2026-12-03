// MYT-610: int -> float widening applies to values, not arrays: an int[]
// argument for a float[] method parameter is still rejected (arrays are
// invariant).
class Sum {
    public constructor() {}
    public function total(float[] xs): float { return xs[0]; }
}

int[] a = [1, 2];
print(new Sum().total(a));
