// A Crate<Tag> is a Source<Tag>, not a Source<Num>.
class Num { constructor() { } }
class Tag { constructor() { } }
interface Source<T> { }
class Crate<T> implements Source<T> { constructor() { } }

function take(Source<Num> p): string { return "Source"; }
function take(int p): string { return "int"; }

print(take(new Crate<Tag>()));
