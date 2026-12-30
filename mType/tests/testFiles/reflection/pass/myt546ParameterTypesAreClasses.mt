// MYT-546: Method.getParameterTypes() and Constructor.getParameterTypes()
// are Class[]; Parameter.getType() a Class, isNullable() the declared `?`,
// getTypeName() the canonical name. The string forms moved to
// getParameterTypeNames().
import * from "../../lib/reflect/Class.mt";

interface Shape { }
class Num { }

class Account {
    public constructor(string owner, Num? limit, int[] history) { }
    public function transfer(Account to, Shape? via, float amount): void { }
}

Class account = Class::forName("Account");
Method transfer = account.getDeclaredMethod("transfer", 3);
Class[] types = transfer.getParameterTypes();
string[] typeNames = transfer.getParameterTypeNames();
for (int i = 0; i < types.length; i = i + 1) {
    print("transfer " + i + ": " + typeNames[i] + " / " + types[i].getName());
}
Parameter[] params = transfer.getParameters();
for (int i = 0; i < params.length; i = i + 1) {
    Parameter p = params[i];
    print("param " + p.getName() + ": " + p.getType().getName() + " nullable=" + p.isNullable() +
          " interface=" + p.getType().isInterface());
}
print("to is Account: " + (types[0] == account));

Constructor ctor = account.getDeclaredConstructor(3);
Class[] ctorTypes = ctor.getParameterTypes();
string[] ctorNames = ctor.getParameterTypeNames();
for (int i = 0; i < ctorTypes.length; i = i + 1) {
    print("ctor " + i + ": " + ctorNames[i] + " / " + ctorTypes[i].getName() + " array=" + ctorTypes[i].isArray());
}
Parameter[] ctorParams = ctor.getParameters();
print("limit nullable: " + ctorParams[1].isNullable() + ", owner nullable: " + ctorParams[0].isNullable());

// Expected output:
// transfer 0: Account / Account
// transfer 1: Shape / Shape
// transfer 2: float / float
// param to: Account nullable=false interface=false
// param via: Shape nullable=true interface=true
// param amount: float nullable=false interface=false
// to is Account: true
// ctor 0: string / string array=false
// ctor 1: Num / Num array=false
// ctor 2: int[] / int[] array=true
// limit nullable: true, owner nullable: false
