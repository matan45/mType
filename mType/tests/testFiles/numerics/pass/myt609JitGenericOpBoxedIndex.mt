// MYT-609: the result of a generic (untyped) - * / % + on Int boxes, used as
// an array index or cast back to int, in JIT-compiled functions. The
// generic op returns a boxed value; its int payload must be mirrored for the
// array access, which reads it directly. It was not, so the JIT read a stale
// index (23000 instead of 15000 for `a - b`).
import * from "../../lib/primitives/Int.mt";
import * from "../support/Held.mt";

function sub(int[] arr, Int a, Int b): int {
    return arr[keep<Int>(a).as(new Same<Int>()).get() - keep<Int>(b).as(new Same<Int>()).get()];
}

function div(int[] arr, Int a, Int b): int {
    return arr[keep<Int>(a).as(new Same<Int>()).get() / keep<Int>(b).as(new Same<Int>()).get()];
}

function mod(int[] arr, Int a, Int b): int {
    return arr[keep<Int>(a).as(new Same<Int>()).get() % keep<Int>(b).as(new Same<Int>()).get()];
}

function add(int[] arr, Int a, Int b): int {
    return arr[keep<Int>(a).as(new Same<Int>()).get() + keep<Int>(b).as(new Same<Int>()).get()];
}

function castBack(int[] arr, Int a, Int b): int {
    return arr[(int) (keep<Int>(a).as(new Same<Int>()).get() - keep<Int>(b).as(new Same<Int>()).get())];
}

int[] arr = new int[10];
for (int i = 0; i < 10; i = i + 1) {
    arr[i] = i * 10;
}
int s = 0;
int d = 0;
int m = 0;
int p = 0;
int c = 0;
for (int i = 0; i < 500; i = i + 1) {
    s = s + sub(arr, new Int(5), new Int(2));
    d = d + div(arr, new Int(5), new Int(2));
    m = m + mod(arr, new Int(5), new Int(2));
    p = p + add(arr, new Int(5), new Int(2));
    c = c + castBack(arr, new Int(5), new Int(2));
}
print(s);
print(d);
print(m);
print(p);
print(c);

// Expected output:
// 15000
// 10000
// 5000
// 35000
// 15000
