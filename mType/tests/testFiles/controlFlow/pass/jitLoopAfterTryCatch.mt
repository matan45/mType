// MYT-738: a try statement leaves nothing on the operand stack, however it is
// left: a loop that runs after it in the same call can be compiled. (A loop
// with a try statement inside is not.)
import * from "../../lib/exceptions/Exception.mt";

function odd(int i): int {
    if (i % 2 == 1) { throw new Exception("odd"); }
    return i;
}

function count(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i++) { sum = sum + i % 7; }
    return sum;
}

function afterCatch(): int {
    int caught = 0;
    for (int i = 0; i < 6; i++) {
        try {
            caught = caught + 100 * odd(i);
        } catch (Exception e) {
            caught++;
        }
    }
    int sum = caught;
    for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
    return sum;
}

function afterFinally(): int {
    int sum = 0;
    for (int i = 0; i < 6; i++) {
        try {
            if (i == 1) { continue; }
            if (i == 4) { break; }
            sum = sum + 10;
        } finally {
            sum = sum + 1;
        }
    }
    for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
    return sum;
}

function insideCatch(): int {
    int sum = 0;
    try {
        sum = 1 + odd(1);
    } catch (Exception e) {
        for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
    }
    return sum;
}

function insideFinally(): int {
    int sum = 0;
    try {
        return 3;
    } finally {
        for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
        print("in finally " + sum);
    }
}

print(afterCatch());
print(afterFinally());
print(insideCatch());
print(insideFinally());

int caught = 0;
for (int i = 0; i < 4; i++) {
    try {
        print("got " + odd(i));
    } catch (Exception e) {
        caught++;
    } finally {
        caught = caught + 10;
    }
}
int sum = 0;
for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
print(caught + " " + sum);
