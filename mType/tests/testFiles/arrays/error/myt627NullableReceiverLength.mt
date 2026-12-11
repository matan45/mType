// MYT-627: `.length` on a nullable class receiver is a field read, so a plain
// `.` is rejected like any other field ("Cannot access field 'length' on
// nullable receiver"); it compiled as an array length.
class Rope {
    public int length;
    public constructor(int n) { this.length = n; }
}

Rope? r = new Rope(3);
print(r.length);
