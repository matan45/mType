// MYT-742: a file is imported before the program runs, whatever the import is
// written in.
function f(): int {
    import * from "../../lib/primitives/Int.mt";
    return new Int(1).getValue();
}
print(f());
