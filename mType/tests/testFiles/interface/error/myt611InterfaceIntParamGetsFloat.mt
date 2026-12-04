// MYT-611: a float does not narrow to an int parameter through an interface.
// This used to compile and hand the float to the implementation's int.
interface Take { function apply(int v): int; }

class Id implements Take {
    public constructor() {}
    public function apply(int v): int { return v; }
}

Take t = new Id();
print(t.apply(2.5));
