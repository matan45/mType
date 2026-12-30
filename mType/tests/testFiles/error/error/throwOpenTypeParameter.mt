import * from "../../lib/exceptions/Exception.mt";

function <T> fail(T problem, bool now): void {
    if (now) { throw problem; }
}

fail(new Exception("x"), false);
