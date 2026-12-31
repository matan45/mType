// Error: a lambda does not become async by the function it is written in.

import { Int } from "../../lib/primitives/Int.mt";

interface Source {
    function get(): Int;
}

function async five(): Promise<Int> {
    return new Int(5);
}

function async main(): Promise<Int> {
    Source source = () -> {
        return await five();
    };
    return source.get();
}

print(await main());
