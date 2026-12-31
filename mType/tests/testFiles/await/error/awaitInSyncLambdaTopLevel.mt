// Error: the top level may await, but a lambda written there is a function of
// its own, and this one is not async.

import { Int } from "../../lib/primitives/Int.mt";

interface Source {
    function get(): Int;
}

function async five(): Promise<Int> {
    return new Int(5);
}

Source source = () -> await five();
print(source.get());
