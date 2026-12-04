// MYT-612: `obj.field++` writes the field, so a nullable receiver is
// rejected as for `obj.field = v`; it compiled and failed at run time.
class Box { public int value; public constructor(int v) { this.value = v; } }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

Box? b = find(1);
b.value++;
print("unreachable");
