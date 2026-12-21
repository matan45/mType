// MYT-498: an exception class whose parent is generic is still an
// Exception: it can be caught by its own type and listed in @Throw.
import * from "../../lib/exceptions/Exception.mt";

class Tag { }

class Err<T> extends Exception {
    public constructor(string m): super(m) {}
}

class TagErr extends Err<Tag> {
    public constructor(string m): super(m) {}
}

class Svc {
    @Throw(exceptions = [TagErr])
    public function load(): string { throw new TagErr("boom"); }
}

try {
    new Svc().load();
} catch (TagErr e) {
    print("caught " + e.getMessage());
}

// Expected output:
// caught boom
