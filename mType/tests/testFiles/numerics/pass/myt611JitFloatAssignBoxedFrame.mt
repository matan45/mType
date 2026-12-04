// MYT-611: the float-literal store after a branch in a loop that also builds a
// string, which compiles with boxed operand slots.
float t = 0.0;
float d = 2.0;
string tag = "";
for (int i = 0; i < 3000; i = i + 1) {
    if (i >= 0) { d = 1.5; }
    if (i == 2999) { tag = "n=" + i; }
    t = t + d;
}
print(t);
print(tag);

// Expected output:
// 4500
// n=2999
