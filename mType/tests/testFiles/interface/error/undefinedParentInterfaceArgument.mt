// MYT-748 error: a type argument of a parent interface has to exist.
interface Source<T> {
    function next(): T;
}

interface Named extends Source<Missing> {
    function name(): string;
}

print("no source made");
