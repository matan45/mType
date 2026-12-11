// MYT-613: compiled against the myt612LibraryMemberTypes library stubs. An
// argument of the wrong class for a library class's static method.
function f(): int { Box b = Holder::wrap(new Tag()); return 0; }
