// MYT-606: comparing an int with a float compares the values. `i > f` used
// to fail with "GT requires numeric operands", and `2 == 2.0` was false.
int i = 2;
float f = 1.5;
print(i > f);
print(i < f);
print(i >= 2.0);
print(f <= i);
print(i == 2.0);
print(2.0 == i);
print(i != 2.0);
print(3 > f);

// Expected output:
// true
// false
// true
// true
// true
// true
// false
// true
