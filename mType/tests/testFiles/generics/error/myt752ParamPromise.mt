// MYT-752 (1): a Promise<T> is no Promise<Num>.
class Num { public constructor() { } }

function async <T> load(T value): Promise<T> { return value; }
function <T> loadNum(T value): Promise<Num> { return load<T>(value); }

print(loadNum<Object>(new Object()) != null);
