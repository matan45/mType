// MYT-728: a generated constructor takes null for a nullable field.
class Apple {
    public int grams = 4;
    public constructor() { }
}

@AllArgsConstructor
class Point { public Apple? a; public int n; }
@AllArgsConstructor
class Deep extends Point { public Apple[]? row; }
@Data
class Fixed { public final Apple? a; public final string label; }
@Builder
class Built { public Apple? a; public int n; }
// The one written by hand is the same constructor, so none is generated.
@AllArgsConstructor
class Own {
    public Apple? a;
    public constructor(Apple? a) { this.a = a; print("mine"); }
}

print(new Point(null, 2).n);
Apple? some = new Apple();
print(new Point(some, 3).a != null);
Deep d = new Deep(null, 4, null);
print(d.n);
print(d.row == null);
Fixed f = new Fixed(null, "x");
print(f.getA() == null);
print(f.toString());
print(Built::builder().a(null).n(5).build().n);
print(new Own(null).a == null);
