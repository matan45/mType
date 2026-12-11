// MYT-641: bootstrap of "MYT-641 a GC reset keeps a live interpreter's tracked
// objects" (LibraryTestSuite_ProcessState.cpp). Declarations only.
class Link {
    public Link? next;
    public int id;
    public constructor(int id) {
        this.id = id;
        this.next = null;
    }
}

// An object the caller holds on to.
function makeLink(): Link {
    return new Link(7);
}

// Garbage only the cycle collector can free: two objects that hold each
// other and that nothing else reaches once this returns.
function makeGarbageCycle(): int {
    Link a = new Link(1);
    Link b = new Link(2);
    a.next = b;
    b.next = a;
    return a.id + b.id;
}
