// Error: MYT-651 - @Throw on an interface method names a class that does not
// exist.
interface Loader {
    @Throw(exceptions = [NoSuchFailure])
    function load(string path): string;
}

print("unreachable");
