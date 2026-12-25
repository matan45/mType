// MYT-748 error: the types in the signature of an interface have to exist.
interface Source {
    function next(Missing? after): int;
}

print("no source made");
