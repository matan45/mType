// MYT-548 canary (MYT-651): reflection on an interface method reports its async flag
// and its parameters' annotations. Today it reports neither, even from
// source: an async interface method answers isAsync() false and a
// parameter's annotations are not listed. The bytecode format (v19) records
// neither for an interface method either, so once reflection reports them
// from source, a .mtc and a .mtcLib must too. When fixed, the suite runs
// this from source and through a .mtc.
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation IfMark {
    string why = "x";
}

class IfDone {
    public constructor() {
    }
}

interface IfWorker {
    function work(@IfMark(why = "count") int n): int;
    function async later(): Promise<IfDone>;
}

Class worker = Class::forName("IfWorker");
Parameter[] parameters = worker.getMethod("work", 1).getParameters();
print("parameter annotated: " + parameters[0].hasAnnotation("IfMark"));
print("later async: " + worker.getMethod("later", 0).isAsync());

// Expected output:
// parameter annotated: true
// later async: true
