// MYT-698 follow-up: a rejection nobody awaits is reported with its causes.
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

function async fetch(int id): Promise<void> {
    await delay(1);
    throw new IllegalStateException("no line for " + id);
}
function async save(int id): Promise<void> {
    try {
        await fetch(id);
    } catch (IllegalStateException e) {
        throw new RuntimeException("order " + id + " not saved", e);
    }
}

save(3);
print("started");
