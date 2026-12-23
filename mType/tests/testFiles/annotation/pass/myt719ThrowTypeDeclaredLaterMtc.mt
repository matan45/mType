// MYT-719: from a .mtc, @Throw was checked before an exception class declared
// later in the program was registered.
import * from "../../lib/exceptions/Exception.mt";

class Worker {
    public constructor() { }

    @Throw([LateError])
    public function run(): void {
        throw new LateError("late");
    }
}

class LateError extends Exception {
    public constructor(string message) : super(message) { }
}

try {
    new Worker().run();
} catch (LateError e) {
    print(e.getMessage());
}
