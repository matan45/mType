// MYT-653: a declared Promise<X> (an async method's result, a parameter, a
// field) reflects as the built-in Promise class. Promise has no class or
// interface behind it, so these accessors threw ClassNotFoundException
// "Class not found: Promise".
import * from "../../lib/reflect/Class.mt";

class Done { public constructor() { } }

class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class Later<T> {
    public constructor() { }
    public function async wait(T v): Promise<T> { return v; }
}

class Job {
    public Promise<Done> pending;
    public Promise<Done>? maybe;
    public constructor() { }
    public function async run(): Promise<Done> { return new Done(); }
    public function async chain(Promise<Done> first): Promise<Done> { return await first; }
    public function boxed(): Box<Promise<Done>>? { return null; }
}

Class job = Class::forName("Job");
Class ret = job.getDeclaredMethod("run", 0).getReturnType();
print("run returns: " + ret.getName());
print("raw: " + ret.getRawName() + " simple: " + ret.getSimpleName());
print("closed: " + ret.isClosed() + " generic: " + ret.isGeneric());
Class[] args = ret.getTypeArguments();
print("args: " + args.length + " " + args[0].getName());
print("same as forName: " + (ret == Class::forName("Promise<Done>")));

Class open = Class::forName("Promise");
print("open: " + open.getName() + " closed: " + open.isClosed() + " args: " + open.getTypeArguments().length);
print("type parameters: " + open.getTypeParameters().length + " " + open.getTypeParameters()[0].getName());
print("kind: interface=" + ret.isInterface() + " primitive=" + ret.isPrimitive() + " array=" + ret.isArray());
Class? parent = ret.getSuperclass();
if (parent != null) {
    print("super: " + parent.getName() + " modifiers: " + ret.getModifiers());
}
print("methods: " + ret.getMethods().length + " fields: " + ret.getDeclaredFields().length);

Method chain = job.getDeclaredMethod("chain", 1);
print("param: " + chain.getParameterTypes()[0].getName());
print("parameter: " + chain.getParameters()[0].getType().getName());
print("field: " + job.getDeclaredField("pending").getType().getName());
print("nullable field: " + job.getDeclaredField("maybe").getType().getName());
print("nested: " + job.getDeclaredMethod("boxed", 0).getReturnType().getTypeArguments()[0].getName());

Method wait = Class::forName("Later").getDeclaredMethod("wait", 1);
print("erased: " + wait.getReturnType().getName() + " declared: " + wait.getReturnTypeName());

Class obj = Class::forName("Object");
print("Object accepts: " + obj.isAssignableFrom(ret));
print("open accepts closed: " + open.isAssignableFrom(ret));
print("closed accepts open: " + ret.isAssignableFrom(open));
print("closed accepts another: " + ret.isAssignableFrom(Class::forName("Promise<Box<Done>>")));
print("void argument: " + Class::forName("Promise<void>").getTypeArguments()[0].getName());

Class[] want = [Class::forName("Promise<Done>")];
print("getMethod exact: " + job.getDeclaredMethod("chain", want).getName());

try {
    ret.newInstance();
    print("newInstance: no error");
} catch (Exception e) {
    print("newInstance: " + e.getMessage());
}
try {
    Class::forName("Promise<Done, Done>");
    print("two arguments: no error");
} catch (Exception e) {
    print("two arguments: " + e.getMessage());
}
try {
    Class::forName("Promise<int>");
    print("int argument: no error");
} catch (Exception e) {
    print("int argument: " + e.getMessage());
}

// Expected output:
// run returns: Promise<Done>
// raw: Promise simple: Promise
// closed: true generic: true
// args: 1 Done
// same as forName: true
// open: Promise closed: false args: 0
// type parameters: 1 T
// kind: interface=false primitive=false array=false
// super: Object modifiers: 17
// methods: 0 fields: 0
// param: Promise<Done>
// parameter: Promise<Done>
// field: Promise<Done>
// nullable field: Promise<Done>
// nested: Promise<Done>
// erased: Promise declared: Promise<T>
// Object accepts: true
// open accepts closed: true
// closed accepts open: false
// closed accepts another: false
// void argument: void
// getMethod exact: chain
// newInstance: Cannot instantiate promise type: Promise<Done>
// two arguments: Invalid type name: Promise takes one type argument in 'Promise<Done, Done>'
// int argument: Class not found: int
