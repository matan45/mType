// MYT-740: every bound is checked, not only the first.
interface Named { function name(): string; }
interface Sized { function size(): int; }
class Tag implements Named { public function name(): string { return "tag"; } }
class Both<T extends Named, T extends Sized> { }
Both<Tag>? both = null;
print("unreachable");
