// MYT-550: an interface's same-arity overloads are each listed (they used
// to be deduplicated by name and arity), each found by its parameter types,
// and each invoked runs the implementation of that overload.
import * from "../../lib/reflect/Class.mt";

interface Sink {
    function accept(int x): string;
    function accept(string s): string;
}

class Logger implements Sink {
    public function accept(int x): string {
        return "logged int " + x;
    }

    public function accept(string s): string {
        return "logged string " + s;
    }
}

Class sink = Class::forName("Sink");
print("methods listed: " + sink.getMethods().length);
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
Object[] arg = new Object[1];
arg[0] = 4;
print(sink.getMethod("accept", intType).invoke(new Logger(), arg));
arg[0] = "hi";
print(sink.getMethod("accept", stringType).invoke(new Logger(), arg));

// Expected output:
// methods listed: 2
// logged int 4
// logged string hi
