// MYT-606: [1, 2.5] is a float[], so an int[] target rejects it. It used to
// be typed int[] from its first element and accepted, leaving a float
// inside an int[].
int[] a = [1, 2.5];
print(a[1]);
