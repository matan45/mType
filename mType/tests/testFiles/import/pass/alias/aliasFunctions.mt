// F2: a function imported under an alias can be called, every overload of it,
// in and outside a class. A method of the class wins over the alias, and the
// alias never means a method with the function's own name.
import { twice as dbl, thrice as triple, first as head, maybe as perhaps, ShapeError as Oops } from "shapes.mt";
import * from "../../../lib/primitives/String.mt";

class User {
    public constructor() { }

    public function thrice(int x): int { return -1; }
    public static function first(String[] items): String { return new String("own"); }

    public function run(int x): int { return triple(x); }
    public static function runStatic(int x): int { return triple(x); }
    public static function headOf(String[] items): String { return head(items); }
}

class Own {
    public constructor() { }
    public function dbl(int x): int { return x + 1; }
    public function run(int x): int { return dbl(x); }
}

function main(): void {
    int n = triple(4);
    print(n);
    print(dbl(4));
    print(dbl("ab"));
    print(triple(triple(1)) + triple(2));
    String[] words = [new String("x"), new String("y")];
    print(head(words));
    print(new User().run(5));
    print(User::runStatic(6));
    print(User::headOf(words));
    print(new Own().run(5));
    Oops? found = perhaps(true);
    print(found == null);
    print(perhaps(false) == null);
    int sum = 0;
    User user = new User();
    for (int i = 0; i < 20000; i++) {
        sum = sum + triple(i % 2) + user.run(1);
    }
    print(sum);
}
main();
