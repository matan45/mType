// MYT-738: an int or a bool from a global, from a store to a field or from an
// iterator's next() is in a boxed operand slot. Compiled code read an index, an
// array size, a condition and the operand of ! from the raw stack, where it had
// not been written.
int first = 0;
int third = 2;
int size = 3;
bool off = false;
bool on = true;
int[] numbers = new int[8];
int[][] grid = new int[4][4];
class Cell { public bool set = false; public int at = 1; public constructor() {} }
Cell cell = new Cell();

function index(int v): int {
    numbers[third] = v;
    numbers[first] = numbers[third] + 1;
    grid[third][first] = v;
    return numbers[first] + grid[third][first];
}
function sized(): int { int[] a = new int[size]; return a.length; }
function branches(): int {
    int n = 0;
    if (off) { n = n + 1; } else { n = n + 10; }
    if (!off) { n = n + 100; }
    n = n + (on ? 1000 : 2000);
    if (off || on) { n = n + 10000; }
    if (off && on) { n = n + 20000; }
    return n;
}
function storesAsValues(): int {
    int n = 0;
    if (cell.set = true) { n = 1; }
    numbers[cell.at = 3] = 5;
    if (off = false) { n = n + 2; }
    return n + numbers[3];
}
function walk(int[] a): int {
    int s = 0;
    first = 0;
    while (first < a.length) { s = s * 3 + a[first++]; }
    first = 0;
    return s;
}

int[] five = [1, 2, 3, 4, 5];
int indexed = 0; int lengths = 0; int taken = 0; int stored = 0; int walked = 0;
for (int i = 0; i < 600; i++) {
    indexed = (indexed + index(i)) % 1000003;
    lengths = lengths + sized();
    taken = taken + branches();
    stored = stored + storesAsValues();
    walked = walked + walk(five);
}
print(indexed + " " + lengths + " " + taken + " " + stored + " " + walked);

int looped = 0;
for (int i = 0; i < 2000; i++) {
    if (off) { looped = looped + 1000000; } else { looped = looped + numbers[third]; }
    numbers[third] = i % 5;
}
print(looped);
