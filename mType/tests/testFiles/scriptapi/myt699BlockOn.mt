// Called by ScriptApiNativeTestSuite_BlockOn.cpp.

import * from "../lib/exceptions/IllegalStateException.mt";
import * from "../lib/primitives/Int.mt";

class Host {
    public static function async settled(): Promise<Int> {
        return new Int(4);
    }

    public static function readSettled(): int {
        return blockOn(Host::settled());
    }

    public static function readDelay(): int {
        blockOn(delay(1));
        return 5;
    }

    public static function readOrMessage(): string {
        try {
            return "waited " + Host::readDelay();
        } catch (IllegalStateException e) {
            return e.getMessage();
        }
    }
}
