// MYT-740: the same bound twice.
interface Named { function name(): string; }
class Shelf {
    public function <T extends Named, T extends Named> put(T one): void { }
}
print("unreachable");
