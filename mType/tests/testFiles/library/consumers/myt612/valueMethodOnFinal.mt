// MYT-631: compiled against the myt612LibraryMemberTypes library stubs. The
// stubs carry which methods of a value class change `this` (format v18), so
// calling one on a final variable is refused as it is for a class compiled
// from source. Without the flag the call compiled and ran on a copy.
function f(): int {
    final Tally t = new Tally(1);
    t.bump();
    return t.peek();
}
