// MYT-752 (1): arrays are invariant (MYT-137), also one of a type parameter:
// `sizeOf` could store any object into the caller's Dog[].
class Dog { public constructor() { } }

function sizeOf(Object[] xs): int { return xs.length; }
function <U> countAll(U[] xs): int { return sizeOf(xs); }

print(countAll<Dog>(new Dog[2]));
