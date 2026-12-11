// MYT-610: a parenthesized expression that starts with an uppercase name is
// a cast only when the parentheses hold a whole type. `(MAX < n)` used to be
// read as the generic type `MAX<...` and `(ARR[0])` as an array type, and both
// failed to parse ("Expected '>' for generic type", "Expected token type").
int MAX = 5;
int n = 3;
bool b = (MAX < n);
print(b);
print((MAX > n));
int[] ARR = [7, 8];
int v = (ARR[0]);
print(v);
print((ARR[1]) + 1);
int A = 1;
int B = 2;
int C = 0;
print((A < B >> C));

// Expected output:
// false
// true
// 7
// 9
// true
