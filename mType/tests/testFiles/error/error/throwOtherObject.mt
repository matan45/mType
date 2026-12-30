import * from "../../lib/exceptions/Exception.mt";

class Shape { }

function fail(int n): void {
    if (n > 0) { throw new Shape(); }
}

fail(0);
