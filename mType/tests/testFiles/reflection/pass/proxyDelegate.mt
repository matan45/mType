// MYT-561: a handler that logs and passes each call on to a real object with
// Method.invoke. What the target throws reaches the proxy's caller as the
// InvocationTargetException Method.invoke raised (MYT-552).
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/InvocationTargetException.mt";

@Proxyable
interface Account {
    function deposit(int amount): int;
    function owner(): string;
}

class RealAccount implements Account {
    private int balance;

    public constructor() {
        this.balance = 0;
    }

    public function deposit(int amount): int {
        if (amount < 0) {
            throw new IllegalArgumentException("negative deposit");
        }
        this.balance = this.balance + amount;
        return this.balance;
    }

    public function owner(): string {
        return "ada";
    }
}

class Logging implements InvocationHandler {
    private Account target;

    public constructor(Account target) {
        this.target = target;
    }

    public function invoke(Object proxy, Method method, Object[] args): Object? {
        print("-> " + method.getName());
        Object result = method.invoke(this.target, args);
        print("<- " + method.getName());
        return result;
    }
}

Account a = (Account) Proxy::newProxyInstance(Class::forName("Account"), new Logging(new RealAccount()));
print(a.deposit(10));
print(a.deposit(5));
print(a.owner());
try {
    a.deposit(-1);
    print("not reached");
} catch (InvocationTargetException e) {
    Exception? cause = e.getTargetException();
    if (cause != null) {
        print("target threw: " + cause.getMessage());
    }
}
