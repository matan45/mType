// MYT-752 (1): and what is typed T is no Num.
class Num { public constructor() { } }

function <T> toNum(T value): Num { return value; }

print(toNum<Object>(new Object()) != null);
