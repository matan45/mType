import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

function async price(int id): Promise<Int> {
    await delay(5);
    if (id < 0) {
        throw new RuntimeException("no such product: " + id);
    }
    return new Int(id * 10);
}

try {
    int total = await price(3) + await price(-1);
    print(total);
} catch (RuntimeException e) {
    print("failed: " + e.getMessage());
} finally {
    print("done");
}
