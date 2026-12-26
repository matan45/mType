// MYT-749 error: an element of an `int[]` holds no null, one of an `Int?[]` does.
int[] a = new int[1];
a[0] = null;
