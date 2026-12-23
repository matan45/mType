// MYT-718: uses the class and the function name it has in common with
// same-name-lib.
import * from "Shared.mt";

class Derived extends Shared {
    public constructor() : super() {}
}

function helper(int a): string { return "twin helper"; }

class TwinUser {
    public static function use(): string {
        Labelled<Shared> labelled = new Derived();
        return "twin " + labelled.label(new Shared()) + ", " + helper(1);
    }

    public static function many(int n): int {
        int count = 0;
        for (int i = 0; i < n; i++) {
            if (TwinUser::use() == "twin label 113, twin helper") { count = count + 1; }
        }
        return count;
    }
}
