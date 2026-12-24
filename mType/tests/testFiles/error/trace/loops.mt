// MYT-743: a loop that was compiled while it ran is part of its function's
// frame, whether the function catches the exception or its caller does.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";

class Table {
    public static function cell(int[] cells, int row, int column): int { return cells[row + column]; }
    public static function add(int a, int b): int {
        if (b == 23) { throw new Exception("add " + a); }
        return a + b;
    }
}

function fill(int size): int {
    int[] cells = new int[20];
    int sum = 0;
    for (int i = 0; i < size; i++) {
        cells[i] = i;
        sum = sum + cells[i];
    }
    return sum;
}
function nested(int[] cells, int rows): int {
    int sum = 0;
    for (int row = 0; row < rows; row++) {
        for (int column = 20; column > 10; column--) {
            sum = sum + Table::cell(cells, row, column) + 1;
        }
    }
    return sum;
}
function calls(int count): int {
    int sum = 0;
    int i = 0;
    while (i < count) {
        sum = Table::add(sum, i);
        i = i + 1;
    }
    return sum;
}
function caughtInside(int[] cells): int {
    int sum = 0;
    for (int i = 0; i < 32; i++) {
        try {
            sum = sum + cells[i] + 1;
        } catch (Exception e) {
            print("inside at " + i + " with " + sum);
            print(e.getStackTrace());
        }
    }
    return sum;
}
function rethrown(int count): int {
    try {
        return calls(count);
    } catch (Exception e) {
        print(e.getStackTrace());
        throw e;
    } finally {
        print("finally");
    }
}

int[] cells = new int[30];
print(fill(20));
try { fill(25); } catch (IndexOutOfBoundsException e) { print(e.getStackTrace()); }
print(nested(cells, 10));
try { nested(cells, 15); } catch (Exception e) { print(e.getStackTrace()); }
print(calls(20));
try { calls(30); } catch (Exception e) { print(e.getMessage()); print(e.getStackTrace()); }
print(caughtInside(cells));
try { rethrown(30); } catch (Exception e) { print(e.getStackTrace()); }

int total = 0;
try {
    for (int i = 0; i < 40; i++) { total = total + cells[i] + 8; }
} catch (Exception e) {
    print("script loop with " + total);
    print(e.getStackTrace());
}
