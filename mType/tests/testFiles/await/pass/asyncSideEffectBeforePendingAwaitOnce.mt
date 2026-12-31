// MYT-685: what an async function did before its first real wait happens once,
// from the first call on.
import { Int } from "../../lib/primitives/Int.mt";

class Effects { public static int before = 0; public static int after = 0; }

function async counted(int n): Promise<Int> {
    Effects::before = Effects::before + 1;
    print("call " + n);
    await delay(1);
    Effects::after = Effects::after + 1;
    return n;
}

function async main(): Promise<void> {
    Promise<Int> a = counted(1);
    Promise<Int> b = counted(2);
    print(Effects::before + " " + Effects::after);
    print((await a).getValue() + (await b).getValue());
    print(Effects::before + " " + Effects::after);
}

main();
