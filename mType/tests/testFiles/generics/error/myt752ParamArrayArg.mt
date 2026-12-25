// MYT-752 (1): an array of another type for a T[].
class Num { public constructor() { } }

function <T> sizeOf(T[] values): int { return values.length; }
function <T> count(T value): int { return sizeOf<T>(new Num[2]); }

print(count<Object>(new Object()));
