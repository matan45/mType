// MYT-718: annotations have a name space of their own, so one named Method
// does not clash with the library getClass() brings in.
annotation Method {
    int order;
}

@Method(order = 3)
class Step {
    public constructor() {}
}

print(new Step().getClass().getAnnotation("Method")?.getInt("order"));
