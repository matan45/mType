// MYT-612: compiled against the myt612LibraryMemberTypes library stubs.
// MYT-613: an argument of the wrong class for a library class's method is an
// error (it compiled: library method arguments were not checked).
function f(Holder h): int { h.put(new Tag()); return 0; }
