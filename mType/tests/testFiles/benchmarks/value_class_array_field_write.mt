// MYT-612: element-field writes on a value-class array (`a[i].x = v`) in a
// hot function. Since MYT-612 a load shares the stored value object and
// ARRAY_SET_FIELD copies it before the write (copy on write); this measures
// the cost that moved from every element load to every element-field write.
// The array has 8 elements: object arrays of 16 or more used another storage
// until MYT-655 (see object_array_field_hot).
value class P {
    public int x;
    public int y;
    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

function writeAll(P[] a, int base): int {
    for (int i = 0; i < a.length; i = i + 1) {
        a[i].x = base + i;
    }
    return a[a.length - 1].x;
}

int M = 8;
P[] data = new P[M];
for (int i = 0; i < M; i = i + 1) {
    data[i] = new P(i, i);
}

int N = 250000;
int last = 0;
for (int j = 0; j < N; j = j + 1) {
    last = writeAll(data, j);
}
print("value_class_array_field_write last=" + last);
