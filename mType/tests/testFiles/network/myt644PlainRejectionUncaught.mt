// MYT-644: an uncaught text-only rejection is reported with its message,
// located at the await (it used to read "Error at <unknown>:1:1: User
// exception thrown: RuntimeException"). Run by LibraryTestSuite_NetErrors.cpp.
import * from "../lib/exceptions/RuntimeException.mt";

await __native__myt644_rejectLater("nobody catches this");
