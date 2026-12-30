// MYT-544: forName resolves closed generics whose arguments are interfaces,
// and closed interfaces; getTypeArguments() gives each argument's mirror.
import * from "../../lib/reflect/Class.mt";

interface Source<T> {
    function next(): T;
}

class Num { }

class Box<T> {
    public T? item;
}

Class boxOfSource = Class::forName("Box<Source<Num>>");
print("name: " + boxOfSource.getName());
print("closed: " + boxOfSource.isClosed() + ", interface: " + boxOfSource.isInterface());
Class[] args = boxOfSource.getTypeArguments();
Class source = args[0];
print("argument: " + source.getName() + ", interface: " + source.isInterface() + ", closed: " + source.isClosed());
Class[] inner = source.getTypeArguments();
print("inner argument: " + inner[0].getName());
print("same closed interface: " + (source == Class::forName("Source<Num>")));
print("raw: " + source.getRawName() + ", open differs: " + (source != Class::forName("Source")));
print("open Source params: " + Class::forName("Source").getTypeParameterNames()[0]);
print("closed lists methods: " + source.getMethods().length);

// Expected output:
// name: Box<Source<Num>>
// closed: true, interface: false
// argument: Source<Num>, interface: true, closed: true
// inner argument: Num
// same closed interface: true
// raw: Source, open differs: true
// open Source params: T
// closed lists methods: 1
