// A function that fails after its wait rejects the promise its caller holds;
// the callers that awaited it get the exception, one level after the other.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async load(int id): Promise<Int> {
    await delay(1);
    if (id % 2 == 0) { throw new IllegalStateException("no item " + id); }
    return id;
}

function async loadNext(int id): Promise<Int> {
    print("next of " + id);
    Int item = await load(id + 1);
    print("have " + item.getValue());
    return item;
}

function async guarded(int id): Promise<Int> {
    try {
        return await loadNext(id);
    } catch (IllegalStateException e) {
        print("caught " + e.getMessage());
        return -id;
    }
}

function async main(): Promise<void> {
    Promise<Int> three = guarded(3);
    Promise<Int> four = guarded(4);
    print("main goes on");
    print((await three).getValue() + " " + (await four).getValue());
}

main();
