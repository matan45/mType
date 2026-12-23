import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
// Awaits that really wait, in loops hot enough for the JIT: from the first
// iteration on, or only after the loop was compiled with settled promises.
// The number of effects shows that nothing runs twice.
class Effects { public static int count = 0; }

function async slow(int a): Promise<Int> { Effects::count = Effects::count + 1; await delay(0); return new Int(a); }
function async sumOfSlow(int a): Promise<Int> {
    int x = 0;
    for (int j = 0; j < 3; j++) { x = x + (await slow(j)).getValue(); }
    return new Int(x + a);
}
function async waitsEveryTime(int n): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n; i++) { await delay(0); s = s + 1; }
    return new Int(s);
}
function async waitsLate(int n): Promise<Int> {
    int s = 0;
    int waits = 0;
    for (int i = 0; i < n; i++) {
        s = s * 3 % 1009 + (i > 700 && i % 50 == 0 ? 7 : 1);
        if (i > 700 && i % 50 == 0) { await delay(0); waits = waits + 1; }
    }
    return new Int(s * 100 + waits);
}
function async callsLate(int n): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n; i++) { s = s + (await sumOfSlow(i)).getValue() % 10; }
    return new Int(s);
}

function async main(): Promise<Int> {
    print((await waitsEveryTime(620)).getValue());
    print((await waitsLate(900)).getValue());
    print(Effects::count);
    print((await callsLate(210)).getValue());
    print(Effects::count);
    return new Int(0);
}
await main();
