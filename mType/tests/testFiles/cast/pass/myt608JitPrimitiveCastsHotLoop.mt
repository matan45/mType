// MYT-608: primitive casts in JIT-compiled code convert exactly as the
// interpreter's: (int) of a float truncates, (int) of a numeric string
// parses, (string) of an int formats it, (float) of an int widens.
// `conv` is compiled after 100 calls. The JIT used to leave strings and
// string targets unconverted.
function conv(int k, float f, string s): int {
    int total = (int) f + (int) s;
    string t = (string) k;
    if (t == "7") { total = total + 1000; }
    float g = (float) k;
    if (g == 7.0) { total = total + 100000; }
    return total;
}

int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    sum = sum + conv(7, 2.9, "40");
}
print(sum);

// Expected output:
// 30312600
