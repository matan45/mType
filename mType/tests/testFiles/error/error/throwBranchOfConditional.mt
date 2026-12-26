import * from "../../lib/exceptions/Exception.mt";

function fail(int n): void {
    if (n > 0) { throw n > 1 ? new Exception("big") : null; }
}

fail(0);
