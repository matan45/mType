// MYT-499: a `?` follows a type; `<?>` used to be read as the diamond `<>`.
class Bin<T> {
    public int size = 0;
}
Bin<Bin<Object>> b = new Bin<?>();
print("unreachable");
