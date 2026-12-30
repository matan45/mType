// Error: MYT-651 - an interface method is a METHOD target: a FIELD-only
// annotation is rejected there.
import * from "../../lib/annotations/Targets.mt";

@Target([FIELD])
annotation FieldOnly { }

interface Worker {
    @FieldOnly
    function run(): void;
}

print("unreachable");
