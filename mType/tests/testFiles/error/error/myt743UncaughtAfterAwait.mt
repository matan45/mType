// MYT-743: an exception that `await` passes on is reported where it was
// thrown; the report ends with the await it left through.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

function async load(int id): Promise<Int> {
    if (id > 0) { throw new Exception("no item " + id); }
    return new Int(id);
}
function async first(): Promise<Int> {
    Int item = await load(7);
    return item;
}
await first();
