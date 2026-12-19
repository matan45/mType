// MYT-651: @Throw on an interface method names exception classes. They are
// checked once classes are registered, so the class may follow the interface.
import * from "../../lib/exceptions/Exception.mt";

interface Loader {
    @Throw(exceptions = [LoadFailed])
    function load(string path): string;
}

class LoadFailed extends Exception {
    constructor(string m): super(m) {}
}

class FileLoader implements Loader {
    public function load(string path): string { return "loaded " + path; }
}

Loader loader = new FileLoader();
print(loader.load("a.txt"));

// Expected output:
// loaded a.txt
