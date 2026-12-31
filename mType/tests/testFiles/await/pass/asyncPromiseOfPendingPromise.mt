// An async function whose value is a promise that still waits: one await gives
// that promise, a second one its value. A plain function passes a promise on.
import { Int } from "../../lib/primitives/Int.mt";

function async inner(int n): Promise<Int> {
    await delay(5);
    print("inner " + n);
    return n;
}

function async outer(int n): Promise<Promise<Int>> {
    await delay(1);
    print("outer " + n);
    return inner(n);
}

function passed(int n): Promise<Int> { return inner(n); }

function async main(): Promise<void> {
    Promise<Promise<Int>> call = outer(1);
    print("called");
    Promise<Int> one = await call;
    print("have the inner promise");
    print("value " + (await one).getValue());
    Promise<Int> two = passed(2);
    print("passed on");
    print("value " + (await two).getValue());
}

main();
