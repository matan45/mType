// MYT-565 probe 6 (tripwire): a bounded method type parameter on an INTERFACE
// method, written the natural way: `<K extends Comparable<K>>`. The closing
// `>>` lexes as one token; the interface-method parser checks for a literal
// `>` (InterfaceParser.cpp) instead of using the `>>`-aware helper that class
// methods and functions use, so the declaration fails to parse.
// Design element: `function <K extends Comparable<K>> sortedBy(...)`,
// `minBy`, `maxBy` on the Stream interface (MYT-576 / MYT-578).
// Workaround: probeBoundedInterfaceMethodTypeParamUnbounded.mt (unbounded `<K>`
// on the interface). A space before `>` does NOT help (...Spaced.mt).
// Tripwire (MYT-593): flips when the parser is fixed; then un-skip
// interface/pass/probeBoundedInterfaceMethodTypeParamTarget.mt.

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K extends Comparable<K>> better(K a, K b): K;
}

print("unreachable");

// Expected error: Expected '>' after generic type parameters
