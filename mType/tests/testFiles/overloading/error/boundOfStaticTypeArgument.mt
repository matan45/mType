// MYT-750: the written type argument of a static call keeps the bound too.
class Animal { public constructor() { } }
class Rock { public constructor() { } }
class K { public static function <T extends Animal> s(T? a): string { return "animal"; } }
print(K::s<Rock>(null));
