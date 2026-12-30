// MYT-659: without lib/reflect, a user class named Method (or Field) is an
// ordinary class: its own invoke and get run, though they are final and have
// the wrappers' arity and Method even has lib/reflect's _nativeHandle field
// (the intrinsic checks that lib/reflect is loaded).
class Method {
    private int _nativeHandle;

    public constructor() {
        this._nativeHandle = 1;
    }

    public final function invoke(Object? instance, Object[] args): Object {
        print("user invoke with " + args.length + " argument(s)");
        return this;
    }
}

class Field {
    public constructor() { }

    public final function get(Object? instance): Object {
        print("user get");
        return this;
    }
}

Object[] args = new Object[2];
Method m = new Method();
print("result is the receiver: " + (m.invoke(null, args) == m));
Field f = new Field();
print("get result is the receiver: " + (f.get(null) == f));

// Expected output:
// user invoke with 2 argument(s)
// result is the receiver: true
// user get
// get result is the receiver: true
