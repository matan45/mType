// MYT-594: methods every class inherits from Object satisfy an interface, as
// in Java and C#. Plain declares no hashCode(), but Object's public
// hashCode(): int matches Hashable.

interface Hashable {
    function hashCode(): int;
}

class Plain implements Hashable {
    public constructor() {}
}

Plain p = new Plain();
Hashable h = p;
print(h.hashCode() == p.hashCode());

// Expected output:
// true
