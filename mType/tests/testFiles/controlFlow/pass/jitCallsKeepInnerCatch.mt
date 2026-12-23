import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
// A compiled loop or function calls an interpreted function (it has a try),
// which calls a compiled one that throws: the inner catch and finally run.
class Trace { public static int finals = 0; }

function thrower(int a): int { if (a % 23 == 11) { throw new IllegalStateException("thrown " + a); } return a; }
function twice(int a, int b): int { return a * b; }

function inner(int a): int {
    int acc = 0;
    try { acc = twice(thrower(a), 2); } catch (Exception e) { acc = 500; }
    return acc;
}
function innerFinally(int a): int {
    int acc = 1;
    try {
        try { acc = thrower(a) + acc; } finally { Trace::finals = Trace::finals + 1; }
    } catch (IllegalStateException e) { acc = strLength(e.getMessage()); }
    return acc;
}
function wrongCatch(int a): int {
    try { return thrower(a); } catch (IllegalArgumentException e) { return -1; }
}
function through(int a): int { return wrongCatch(a) + 1; }

function hot(int n): int {
    int acc = 0;
    for (int i = 0; i < n; i++) { acc = (acc * 3 + inner(i) + innerFinally(i)) % 100003; }
    return acc;
}
function outer(int n): int {
    int caught = 0;
    for (int i = 0; i < n; i++) {
        try { caught = caught + through(i); } catch (IllegalStateException e) { caught = caught + 1000000; }
    }
    return caught;
}
for (int k = 0; k < 3; k++) { print(hot(700)); print(outer(500)); }
print(Trace::finals);
