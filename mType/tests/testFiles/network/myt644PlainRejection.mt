// MYT-644: an awaited promise a native rejected with text only (no exception
// object) is caught as a RuntimeException carrying that text. It used to be
// uncatchable. The natives are registered by the test
// (LibraryTestSuite_NetErrors.cpp); `report` hands each result back to it.
import * from "../lib/exceptions/RuntimeException.mt";

// Rejected before the await sees it.
try {
    await __native__myt644_rejectNow("rejected at once");
    __native__myt644_report("FAIL: resolved");
} catch (RuntimeException e) {
    __native__myt644_report("caught: " + e.getMessage());
}

// Rejected later, by the event loop, while the script waits.
try {
    await __native__myt644_rejectLater("rejected later");
    __native__myt644_report("FAIL: resolved");
} catch (Exception e) {
    __native__myt644_report("caught: " + e.getMessage());
}

// Inside an async function, across its boundary.
function async waitFor(): Promise<void> {
    await __native__myt644_rejectLater("rejected in async function");
}

try {
    await waitFor();
    __native__myt644_report("FAIL: resolved");
} catch (RuntimeException e) {
    __native__myt644_report("caught: " + e.getMessage());
}
