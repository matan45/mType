// super.m() is checked when compiling, as this.m() is.
class Base {
}

class Derived extends Base {
    public function call(): void {
        super.nope();
    }
}
print("unreachable");
