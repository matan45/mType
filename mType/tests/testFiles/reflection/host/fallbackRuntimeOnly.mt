// MYT-541 / MYT-552 / MYT-555: bootstrap of host tests (ReflectionTestSuite,
// setupMyt555Tests) for a program that does not import lib/reflect. Only
// RuntimeException and IllegalStateException are loaded, so a reflection
// failure falls back to RuntimeException and a target's exception is not
// wrapped (InvocationTargetException is not loaded). Scripts cannot reach
// these paths any more (MYT-555 removed the raw natives that needed no
// import), so the host calls the natives that take raw ids.
import * from "../../lib/exceptions/IllegalStateException.mt";

class Holder {
    public int present;

    public constructor() {
        this.present = 1;
    }
}

class Worker {
    public constructor() { }

    public function run(): void {
        throw new IllegalStateException("raw");
    }
}
