// An exception class whose parent takes a code.
import * from "../../lib/exceptions/Exception.mt";

class CodeException extends Exception {
    public int code;
    public constructor(string text, int code) : super(text) { this.code = code; }
}

class DiskException extends CodeException {
    public constructor(string text) { print(text); }
}

try { throw new DiskException("full"); } catch (DiskException e) { print(e.code); }
