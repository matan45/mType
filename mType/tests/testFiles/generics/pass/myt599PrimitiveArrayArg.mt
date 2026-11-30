// MYT-599: a primitive array is an object, so `int[]` is a valid generic type
// argument in a `new` expression, matching declarations such as `Bx<int[]>`.
// A bare `int` is still rejected (see myt599NewBarePrimitive).

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

int[] xs = [1, 2, 3, 4];
Bx<int[]> b = new Bx<int[]>(xs);
int[] ys = b.get();
int sum = 0;
for (int i = 0; i < ys.length; i = i + 1) {
    sum = sum + ys[i];
}
print(sum);

// Expected output:
// 10
