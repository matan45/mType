// Child's two(Part) hides the two(Part?) of its parent, so null is refused.
class Part { public constructor() { } }
class Base { public static function two(Part? part): string { return "base"; } }
class Child extends Base { public static function two(Part part): string { return "child"; } }

Part? none = null;
print(Child::two(none));
