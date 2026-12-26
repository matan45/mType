import * from "../../lib/exceptions/Exception.mt";

function fail(Exception? problem, bool now): void {
    if (now) { throw problem; }
}

fail(null, false);
