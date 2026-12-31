// MYT-685, MYT-694: the same when the function, its async caller and its plain
// caller are compiled and only then the first promise is pending: 300 settled
// calls, then 60 that wait, all started before the first of them goes on.
import { Int } from "../../lib/primitives/Int.mt";

class Effects { public static int before = 0; public static int between = 0; public static int after = 0; }

function async counted(int n): Promise<Int> {
    Effects::before = Effects::before + 1;
    if (n >= 300) { await delay(1); }
    Effects::between = Effects::between + 1;
    if (n >= 330) { await delay(0); }
    Effects::after = Effects::after + 1;
    return n;
}

function async outer(int n): Promise<Int> {
    Effects::before = Effects::before + 1000;
    int mine = n * 3;
    int got = (await counted(n)).getValue();
    Effects::after = Effects::after + 1000;
    return got + mine;
}

function plain(int n): Promise<Int> {
    Effects::before = Effects::before + 1000000;
    Promise<Int> call = outer(n);
    Effects::after = Effects::after + 1000000;
    return call;
}

function async main(): Promise<void> {
    int sum = 0;
    for (int i = 0; i < 300; i++) { sum = sum + (await plain(i)).getValue(); }
    print("warm " + sum + ": " + Effects::before + " " + Effects::between + " " + Effects::after);
    Promise<Int>[] calls = new Promise<Int>[60];
    for (int i = 0; i < 60; i++) { calls[i] = plain(300 + i); }
    print("started: " + Effects::before + " " + Effects::between + " " + Effects::after);
    int wrong = 0;
    for (int i = 0; i < 60; i++) { if ((await calls[i]).getValue() != (300 + i) * 4) { wrong = wrong + 1; } }
    print("ended: " + Effects::before + " " + Effects::between + " " + Effects::after + ", wrong " + wrong);
}

main();
