// The loops of a finally block are compiled as any others. What follows the
// block, an exception or the value of a return, is kept while they run, even
// when they were compiled at a time when the block had nothing to keep.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

ArrayList<Int> three = new ArrayList<Int>();
three.add(new Int(1));
three.add(new Int(2));
three.add(new Int(3));

// At the top level, with an exception in one round of many.
int turns = 0;
for (int k = 0; k <= 2000; k++) {
    try {
        try {
            if (k == 2000) { throw new Exception("round " + k); }
        } finally {
            for (int i = 0; i < 3; i++) { turns++; }
        }
    } catch (Exception e) {
        print("top level: " + e.getMessage() + ", " + turns);
    }
}

// The slots of the first loop are used again by the try statement.
function afterForEach(int k, ArrayList<Int> list): int {
    int sum = 0;
    for (Int x : list) { sum += x.getValue(); }
    try {
        if (k == 2000) { throw new Exception("call " + k); }
    } finally {
        for (Int x : list) { sum += x.getValue(); }
    }
    return sum;
}

// A return in the later calls only.
function lateNumber(int k): int {
    int sum = 0;
    { float a = k + 0.5; float b = a + 1.0; float c = b + 1.0; sum = (a + b + c) > 0.0 ? 1 : 2; }
    try {
        if (k > 1990) { return k * 3 + sum; }
    } finally {
        for (int i = 0; i < 3; i++) { sum++; }
    }
    return sum;
}

function lateText(int k): string {
    int sum = 0;
    { int a = k; int b = a + 1; int c = b + 1; sum = (a + b + c) > 0 ? 1 : 2; }
    try {
        if (k > 1990) { return "text " + k; }
    } finally {
        for (int i = 0; i < 3; i++) { sum++; }
    }
    return "sum " + sum;
}

function lateObject(int k, ArrayList<Int> list): Int? {
    bool any = false;
    for (int i = 0; i < 2; i++) { bool a = i > 0; bool b = !a; bool c = a && b; any = any || c; }
    try {
        if (k > 1990) { return new Int(k); }
    } finally {
        for (Int x : list) { any = any || x.getValue() > 2; }
    }
    return null;
}

// Every way out of the block, through two finally blocks with loops.
function everyWay(int k): string {
    int sum = 0;
    for (int round = 0; round < 3; round++) {
        try {
            try {
                if (k % 500 == 499 && round == 1) { throw new Exception("way " + k); }
                if (k % 5 == 1) { continue; }
                if (k % 5 == 2 && round == 1) { break; }
                if (k % 5 == 3 && round == 2) { return "return " + sum; }
                sum += 100;
            } finally {
                for (int i = 0; i < 4; i++) { sum++; }
            }
        } finally {
            for (int i = 0; i < 2; i++) { sum += 10; }
        }
    }
    return "end " + sum;
}

for (int k = 0; k <= 2000; k++) {
    try {
        int sum = afterForEach(k, three);
        if (k == 1999) { print("no exception: " + sum); }
    } catch (Exception e) {
        print("after a for-each: " + e.getMessage());
    }
}

int numbers = 0;
int texts = 0;
int objects = 0;
for (int k = 0; k < 2000; k++) {
    numbers += lateNumber(k) / 2;
    texts += lateText(k).length();
    Int? found = lateObject(k, three);
    if (found != null) { objects += found.getValue(); }
}
print("late returns: " + numbers + " " + texts + " " + objects);
print(lateNumber(1999) + " " + lateNumber(3) + " " + lateText(1999) + " " + lateText(3));

int ways = 0;
for (int k = 0; k < 2000; k++) {
    try {
        string way = everyWay(k);
        ways += way.length();
        if (k >= 1990) { print(k + ": " + way); }
    } catch (Exception e) {
        print(k + ": " + e.getMessage());
    }
}
print("ways: " + ways);

// Expected output:
// top level: round 2000, 6003
// no exception: 12
// after a for-each: call 2000
// late returns: 30917 10036 17955
// 5998 4 text 1999 sum 4
// 499: way 499
// 999: way 999
// 1499: way 1499
// 1990: end 372
// 1991: end 72
// 1992: end 148
// 1993: return 248
// 1994: end 372
// 1995: end 372
// 1996: end 72
// 1997: end 148
// 1998: return 248
// 1999: way 1999
// ways: 14772
