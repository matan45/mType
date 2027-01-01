// MYT-698 follow-up: every exception that led to the uncaught one is reported,
// the nearest first. Nobody threw the last: it has no place. One without a
// message shows its class.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class SilentException extends Exception {
    public constructor(Exception? cause) : super("", cause) {}
}

function read(): void { throw new SilentException(new Exception("cable pulled")); }
function load(): void {
    try { read(); } catch (Exception e) { throw new RuntimeException("no data", e); }
}
function start(): void {
    try { load(); } catch (RuntimeException e) { throw new RuntimeException("cannot start", e); }
}

start();
