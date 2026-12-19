// MYT-659: bootstrap of the myt659BytecodeShape and myt659ForwarderContract
// callback tests (ReflectionTestSuite_Myt659.cpp). Declarations only: a
// callback bootstrap's top-level code does not run. Each function holds one
// call whose compiled form the test checks.
import * from "../../lib/reflect/Class.mt";

interface Invoker {
    function invoke(Object? instance, Object[] args): Object;
}

// Receivers typed Method, Field and Constructor: the native, no CALL_METHOD.
function viaMethod(Method m, Object target, Object[] args): Object {
    return m.invoke(target, args);
}

function viaField(Field f, Object target): Object {
    return f.get(target);
}

function setField(Field f, Object target, Object value): void {
    f.set(target, value);
}

function viaConstructor(Constructor c, Object[] args): Object {
    return c.newInstance(args);
}

// Not a forwarder: an interface receiver, and Class.newInstance (it passes a
// field, not its parameters).
function viaInterface(Invoker i, Object target, Object[] args): Object {
    return i.invoke(target, args);
}

function viaClassNewInstance(Class c): Object {
    return c.newInstance();
}
