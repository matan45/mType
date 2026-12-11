// MYT-612: compiled against the myt612LibraryMemberTypes library stubs.
// MYT-613: the result of a library class's static method has its declared
// type (it compiled: the call's type was unknown).
function f(): int { Tag t = Holder::make(); return 0; }
