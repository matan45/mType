// Compiled functions that wait late inside try, catch and finally, many at
// once: every call keeps its own exception and value.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Effects { public static int cleaned = 0; }

function async pause(int n): Promise<Int> {
    if (n >= 300) { await delay(1); }
    if (n % 5 == 4) { throw new Exception("e" + n); }
    return n;
}

function async guarded(int n): Promise<Int> {
    int result = 0;
    try {
        result = (await pause(n)).getValue();
    } catch (Exception e) {
        result = strLength(e.getMessage());
        result = result * 1000 + (await pause(n - n % 5)).getValue();
        if (e.getMessage() != "e" + n) { result = -1; }
    } finally {
        result = result + (await pause(n - n % 5)).getValue() * 0;
        Effects::cleaned = Effects::cleaned + 1;
    }
    return result;
}

function expected(int n): int {
    if (n % 5 != 4) { return n; }
    return (strLength("" + n) + 1) * 1000 + n - 4;
}

function async main(): Promise<void> {
    int wrong = 0;
    for (int i = 0; i < 300; i++) { if ((await guarded(i)).getValue() != expected(i)) { wrong = wrong + 1; } }
    Promise<Int>[] calls = new Promise<Int>[100];
    for (int i = 0; i < 100; i++) { calls[i] = guarded(300 + i); }
    print("wrong " + wrong + ", cleaned " + Effects::cleaned);
    for (int i = 99; i >= 0; i--) { if ((await calls[i]).getValue() != expected(300 + i)) { wrong = wrong + 1; } }
    print("wrong " + wrong + ", cleaned " + Effects::cleaned);
}

main();
