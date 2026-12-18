// Array.mt - MYT-557: reflective arrays (Java's java.lang.reflect.Array)
// Part of the mType reflection API
//
// Makes an array from a Class and reads and writes the elements of any
// array without knowing its element type at compile time:
//
//   Object made = Array::newInstance(Class::forName("Animal"), 3);
//   Array::set(made, 0, new Dog("rex"));      // a subclass fits
//   Animal first = (Animal) Array::get(made, 0);
//   print(Array::getLength(made));             // 3
//
// newInstance(c, n).getClass() is Class::forName(c.getName() + "[]"); object
// elements start as null, primitive ones as 0, 0.0, false or "".
// Multi-dimensional creation (an array component) is not supported yet
// (UnsupportedOperationException). get on a multi-dimensional array returns
// a row, which is a view of the array; set cannot replace one.
//
// set converts the value as Field.set does (int widens to float, Int and
// int box and unbox, a lambda fits a functional interface, null only for an
// element that is not a primitive) and makes the checks of a compiled store.
// A null or non-array argument, a wrong element type, a negative length or a
// void, lambda or type-parameter component throws IllegalArgumentException;
// an index out of range throws IndexOutOfBoundsException.
import * from "Class.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/IndexOutOfBoundsException.mt";
import * from "../exceptions/UnsupportedOperationException.mt";

class Array {
    private constructor() {
    }

    // A new componentType[length].
    public static function newInstance(Class componentType, int length): Object {
        return __reflect_arrayNewInstance(componentType, length);
    }

    // The array's length (a multi-dimensional array's first dimension).
    public static function getLength(Object? array): int {
        return __reflect_arrayGetLength(array);
    }

    // The element at `index` (a primitive comes back unboxed, as from Field.get).
    public static function get(Object? array, int index): Object {
        return __reflect_arrayGet(array, index);
    }

    // Stores `value` at `index`, converted to the element type.
    public static function set(Object? array, int index, Object? value): void {
        __reflect_arraySet(array, index, value);
    }
}
