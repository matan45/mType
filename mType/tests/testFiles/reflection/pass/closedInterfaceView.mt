// MYT-558: a closed interface type views its methods the same way: through
// List<Int>, List's own get(int) returns Int and Collection's add(T),
// inherited by List<T> extends Collection<T>, takes an Int and is declared
// by Collection<Int>. Through the open List they stay type parameters.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/interfaces/List.mt";

Class ints = Class::forName("List<Int>");
Method get = ints.getMethod("get", 1);
print("get: " + get.getReturnType().getName() + " by " + get.getDeclaringClass().getName());
Method add = ints.getMethod("add", 1);
print("add: " + add.getParameterTypes()[0].getName() + " by " + add.getDeclaringClass().getName());
Method openAdd = Class::forName("List").getMethod("add", 1);
print("open add: " + openAdd.getParameterTypes()[0].getName() + " by " + openAdd.getDeclaringClass().getName());
print("distinct: " + (add != openAdd));

// Expected output:
// get: Int by List<Int>
// add: Int by Collection<Int>
// open add: T by Collection
// distinct: true
