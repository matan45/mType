// MYT-541: the end of the fallback chain. No exception class is loaded (the
// script imports nothing and calls the natives directly), so the failure is a
// plain runtime error that ends the script; its message still names the
// intended exception class.

class Holder {
    public int present;

    public constructor() {
        this.present = 1;
    }
}

int classHandle = __reflect_forName("Holder");
int fieldHandle = __reflect_getField(classHandle, "nope", false);
print("Should not reach here");
