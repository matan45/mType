// Error: MYT-651 - an interface method's parameter is a PARAMETER target: a
// METHOD-only annotation is rejected there.
import * from "../../lib/annotations/Targets.mt";

@Target([METHOD])
annotation MethodOnly { }

interface Worker {
    function run(@MethodOnly int times): void;
}

print("unreachable");
