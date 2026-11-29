// MYT-565 probe 6b (tripwire): the "obvious" workaround for probe 6, a space
// before the closing `>` (`<K extends Comparable<K> >`), ALSO fails to parse.
// Observed boundary (2026-11-29, both JIT and --no-jit): in an INTERFACE
// method, when the LAST type parameter has a generic bound, the parser needs
// one `>` more than it should. `<K extends Cmp<K>>`, `<K extends Cmp<K> >`
// and `<V, K extends Cmp<K>>` are rejected, `<K extends Cmp<K> > >` is
// (wrongly) accepted, and `<K extends Cmp<K>, V>` parses. Class methods,
// free functions and interface headers are unaffected.
// Working workaround: probeBoundedInterfaceMethodTypeParamUnbounded.mt.
// Tripwire (MYT-593): flips together with probe 6 when the interface-method parser is
// fixed.

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K extends Comparable<K> > better(K a, K b): K;
}

print("unreachable");

// Expected error: Expected '>' after generic type parameters
