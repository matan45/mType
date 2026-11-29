// MYT-593: one `>` too many after a bounded interface-method type parameter,
// `<K extends Comparable<K> > >`, must be rejected. The lexer turns `> >` into
// one `>>`, which closes the bound and the list, so the trailing `>` sits where
// the method name belongs. Before MYT-593 this was wrongly ACCEPTED: the
// interface-method parser consumed the extra `>` as the list closer. Class
// methods already reject the same form with the same message.

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K extends Comparable<K> > > better(K a, K b): K;
}

print("unreachable");

// Expected error: Expected method name
