// MYT-376 round-trip: a const-folded annotation argument (60 * 1000) must
// survive full compilation to a standalone .exe and still be readable through
// reflection at runtime. MYT-718: getClass() brings lib/reflect in, with no
// import and no search path (annotation-const-import keeps both).

annotation Timeout {
    int ms;
}

@Timeout(ms = 60 * 1000)
class Service {
    public constructor() {}
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        Annotation? timeout = new Service().getClass().getAnnotation("Timeout");
        if (timeout != null) {
            print("ms=" + timeout.getInt("ms"));
        }
        print("Annotation const fold round-trip passed");
    }
}
