// A Class carries no nullability: the type of a member declared Holder<Apple?> or
// Apple?[] is the class that such an object has. Its declared name keeps the `?`.
import * from "../../lib/reflect/Class.mt";

class Apple {
}
class Holder<T> {
    public T? value;
}
class Basket {
    public Holder<Apple?>? marked;
    public Holder<Apple>? plain;
    public Apple?[]? row;
    public constructor(Holder<Apple?> marked) {
        this.marked = marked;
    }
    public function pack(Holder<Apple?> x): Holder<Holder<Apple?>?> {
        return new Holder<Holder<Apple?>?>();
    }
}

Holder<Apple?> marked = new Holder<Apple?>();
Class basket = new Basket(marked).getClass();
Field field = basket.getField("marked");
print(field.getType().getName() + " declared " + field.getTypeName());
print(field.getType() == marked.getClass());
print(field.getType() == basket.getField("plain").getType());

Field row = basket.getField("row");
print(row.getType().getName() + " declared " + row.getTypeName());
print(row.getType() == new Apple?[2].getClass());

Method pack = basket.getMethod("pack", [marked.getClass()]);
print(pack.getReturnType().getName() + " declared " + pack.getReturnTypeName());
print(pack.getParameterTypes()[0] == marked.getClass());
print(basket.getConstructor([marked.getClass()]).getParameterTypes()[0].getName());
