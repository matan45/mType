// MYT-606: a literal mixing int and float elements is a float[], whichever
// element comes first (it used to be typed from its first element). The
// int elements are stored as floats.
float[] a = [1, 2.5];
print(a[0] / 2);
float[] b = [2.5, 1];
print(b[1] / 2);
print(a isClassOf float[]);

// Expected output:
// 0.5
// 0.5
// true
