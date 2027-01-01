// Run by C++ (LibraryTestSuite_EventLoop): waits for a promise of the host at
// its top level.
import { Int } from "../../lib/primitives/Int.mt";

function async load(int n): Promise<Int> {
    await __native__myt681_nextFrame();
    return new Int(n);
}

print("got " + (await load(7)).getValue());
