// MYT-376 round-trip: a const-folded annotation argument (60 * 1000) must
// survive full compilation to a standalone .exe and still be readable through
// reflection at runtime. MYT-555: through lib/reflect (the raw int-handle
// natives it used are gone).
import * from "reflect/Class.mt";

annotation Timeout {
    int ms;
}

@Timeout(ms = 60 * 1000)
class Service { }

@EntryPoint
class App {
    public static function main(string[] args): void {
        Annotation? timeout = Class::forName("Service").getAnnotation("Timeout");
        if (timeout != null) {
            print("ms=" + timeout.getInt("ms"));
        }
        print("Annotation const fold round-trip passed");
    }
}
