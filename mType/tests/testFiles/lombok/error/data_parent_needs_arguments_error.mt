// The constructor of @Data calls no parent constructor.
class Base {
    public int id;
    public constructor(int id) { this.id = id; }
}

@Data
class Kid extends Base { private string label = "x"; }

print(new Kid().id);
