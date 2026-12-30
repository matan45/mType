// Proxy.mt - MYT-561 (experimental): an object that implements an interface
// by passing every call to an InvocationHandler, as java.lang.reflect.Proxy
// does.
//
// mType generates no code at run time (docs/spikes/MYT-561-interface-proxies.md).
// The proxy class of an interface is generated when the script is compiled, by
// the optimizer's ProxySynthesisPass, for an interface marked @Proxyable. This
// first version covers an interface that
//   - is declared in the script being compiled (not in one it imports),
//   - is not generic and has no async or generic methods,
//   - extends only interfaces declared in the same script, and
//   - has no two methods with the same name and parameter count.
// The generated class is named "$Proxy$" + the interface name. User code
// cannot spell it, and Library.getClasses() leaves it out.
//
// Names the engine reads (constants/StdlibContract.hpp, stdlib::reflect):
// Proxy, _methodsOf, _checkReturn, InvocationHandler, invoke.
import * from "Class.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/NullPointerException.mt";
import * from "../exceptions/ClassNotFoundException.mt";

// Receives every call made on a proxy. `proxy` is the proxy itself; `method`
// is the interface's Method (the same mirror Class.getMethod returns); `args`
// holds the arguments as they were passed. The result becomes the method's
// return value: return a box for a primitive return type (an Int for int), an
// object for a class or interface type. null is accepted only where the
// return type is nullable; elsewhere the proxy throws NullPointerException.
// The result of a void method is ignored.
interface InvocationHandler {
    function invoke(Object proxy, Method method, Object?[] args): Object?;
}

class Proxy {
    private constructor() { }

    // A new proxy for `iface` that sends every call to `handler`.
    // IllegalArgumentException when `iface` is not an interface or has no
    // generated proxy class (not @Proxyable, or outside the rules above).
    public static function newProxyInstance(Class iface, InvocationHandler handler): Object {
        if (!iface.isInterface()) {
            throw new IllegalArgumentException(iface.getName() + " is not an interface");
        }
        Object[] args = new Object[1];
        args[0] = handler;
        return Proxy::_proxyClassOf(iface).getConstructor(1).newInstance(args);
    }

    private static function _proxyClassOf(Class iface): Class {
        try {
            return Class::forName("$Proxy$" + iface.getName());
        } catch (ClassNotFoundException e) {
            throw new IllegalArgumentException(iface.getName() + " has no proxy class: mark it @Proxyable, " +
                                               "declare it in the script being compiled, and keep it non-generic, " +
                                               "without async or generic methods");
        }
    }

    // Called by generated proxy classes only. The Method of each forwarded
    // method: owners[i] is the interface that declares names[i], with
    // arities[i] parameters.
    public static function _methodsOf(string[] owners, string[] names, int[] arities): Method[] {
        Method[] methods = new Method[names.length];
        for (int i = 0; i < names.length; i = i + 1) {
            methods[i] = Class::forName(owners[i]).getMethod(names[i], arities[i]);
        }
        return methods;
    }

    // Called by generated proxy classes only: a handler's result for a method
    // whose return type is not nullable.
    public static function _checkReturn(Object? value, string method): Object {
        if (value == null) {
            throw new NullPointerException("InvocationHandler returned null from " + method +
                                           ", whose return type is not nullable");
        }
        return value;
    }
}
