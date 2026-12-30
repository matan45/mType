// MYT-753: the order that other languages have.
import { Int } from "../../lib/primitives/Int.mt";
async function f(): Promise<Int> { return new Int(1); }
print(await f());
