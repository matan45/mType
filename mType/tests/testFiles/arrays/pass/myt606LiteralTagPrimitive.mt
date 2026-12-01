// MYT-606: an array literal carries its element type at run time, like
// `new int[n]`. Literals used to be built as Object[] whatever they held,
// so `[1, 2] isClassOf int[]` was false.
int[] xs = [1, 2];
float[] fs = [1.5, 2];
string[] ss = ["a"];
bool[] bs = [true, false];
print(xs isClassOf int[]);
print(fs isClassOf float[]);
print(ss isClassOf string[]);
print(bs isClassOf bool[]);
Object o = xs;
print(o.toString());
print(o isClassOf Object[]);
print(fs[1] / 4);

// Expected output:
// true
// true
// true
// true
// int[2]
// false
// 0.5
