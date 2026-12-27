// MYT-750: one overload has another type, the other a bound that the call breaks.
class Animal { public constructor() { } }
class K {
    public constructor() { }
    public function m(string a, int b): string { return "string"; }
    public function <T extends Animal> m(T a, int b): string { return "animal"; }
}
print(new K().m(1, 2));
