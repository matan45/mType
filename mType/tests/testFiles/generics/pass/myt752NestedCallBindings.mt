// MYT-752 (1): what a call binds its type parameters to is not looked up by the
// calls among its arguments: `T` is a class for `pass`, whatever `same` calls T.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class T {
    public constructor() { }

    public function name(): string { return "a T"; }
}

class Names {
    public constructor() { }

    public static function of(T value): string { return value.name(); }
    public static function <A> isInt(A value): bool { Object o = value; return o isClassOf Int; }
}

function <T> same(T value): T { return value; }
function nameOf(T value): string { return value.name(); }

print(same<String>(Names::of(new T())));
print(same<String>(nameOf(new T())));
print(same<Int>(5) + " " + Names::isInt(5) + " " + Names::isInt("5"));
