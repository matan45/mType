// @Data leaves its constructor out where the parent needs arguments and the
// class has another constructor. A child may stand before its parent.
@Data @AllArgsConstructor
class Kid extends Base { private string label; }

@Data
class Written extends Base {
    private final int size;
    public constructor(int id, int size) : super(id, 9) { this.size = size; }
}

@Data @Builder
class Built extends Kid { private int depth; }

@Data @AllArgsConstructor
class Base { protected int id; private final int key; }

// The parent can be created without arguments: both constructors are there.
@Data @AllArgsConstructor
class Leaf extends Open { private int n; }

@NoArgsConstructor @AllArgsConstructor @Getter
class Open { protected int start; }

class Inner extends Base { public constructor() : super(1, 2) { } }

Kid kid = new Kid(1, 2, "kid");
print(kid.getId() + " " + kid.getKey() + " " + kid.getLabel());
print(new Written(4, 5).toString() + " " + new Written(4, 5).getKey());
Built built = Built::builder().id(6).key(7).label("b").depth(8).build();
print(built.getKey() + " " + built.getLabel() + " " + built.getDepth());
print(new Leaf().getN() + " " + new Leaf(3, 4).getStart() + " " + new Leaf(3, 4).getN());
print(new Inner().getKey());
