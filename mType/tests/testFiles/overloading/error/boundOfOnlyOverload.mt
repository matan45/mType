// MYT-750: the only overload for two arguments: the error names its bound.
class Animal { public constructor() { } }
class K {
    public constructor() { }
    public function m(int a): string { return "one"; }
    public function <T extends Animal> m(T a, int b): string { return "animal"; }
}
print(new K().m(1, 2));
