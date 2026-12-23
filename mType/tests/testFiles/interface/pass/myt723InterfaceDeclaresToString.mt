// MYT-723: a method the interface declares itself wins; Object's overloads of
// the same name stay callable by their parameter count.
interface Shown { function toString(): string; }
interface Padded { function toString(int width): string; }

class Row implements Shown, Padded {
    public function toString(): string { return "row"; }
    public function toString(int width): string { return "row/" + width; }
}

Shown shown = new Row();
Padded padded = new Row();
print(shown.toString());
print(padded.toString(3));
print(padded.toString());
print(shown.equals(shown));
