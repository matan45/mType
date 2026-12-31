// Operands across an await in compiled code that begins to wait late: every
// call has its own, and nothing is computed twice.
import { Int } from "../../lib/primitives/Int.mt";

class Effects { public static int count = 0; }

function mark(int n): int { Effects::count = Effects::count + 1; return n; }
function async later(int n): Promise<Int> { if (n >= 1000) { await delay(1); } return n; }
function three(int a, int b, int c): int { return a * 100 + b * 10 + c; }

function async mixed(int n): Promise<Int> {
    int first = three(mark(n), (await later(n)).getValue(), mark(1));
    int second = mark(n) * 2 + (await later(n)).getValue() * mark(3);
    return first + second;
}

function async main(): Promise<void> {
    int sum = 0;
    for (int i = 0; i < 300; i++) { sum = sum + (await mixed(i)).getValue(); }
    Promise<Int>[] calls = new Promise<Int>[50];
    for (int i = 0; i < 50; i++) { calls[i] = mixed(1000 + i); }
    int during = Effects::count;
    int wrong = 0;
    for (int i = 0; i < 50; i++) {
        int n = 1000 + i;
        if ((await calls[i]).getValue() != n * 115 + 1) { wrong = wrong + 1; }
    }
    print("sum " + sum + ", wrong " + wrong);
    print("effects " + during + " then " + Effects::count);
}

main();
