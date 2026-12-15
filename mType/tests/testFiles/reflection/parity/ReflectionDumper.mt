// MYT-548: prints the whole reflective surface of the parity corpus
// (corpus/src/ReflectionCorpus.mt): kinds, modifiers, superclass, interfaces,
// type parameters with bounds, fields with types, constructors and methods
// with their parameters, annotations with values, async and synthetic flags.
// One line per fact, each starting with the type's name, printed sorted, so
// the output does not depend on the order a registry hands members back. The
// suite runs it from source, from a .mtc and from a .mtcLib and compares the
// three outputs byte for byte.
//
// Gaps in the reflection API (MYT-554), shown rather than skipped: an
// Annotation has no name and Field / Method have no getAnnotations(), so
// annotations are found by probing the corpus's annotation names; counts are
// printed where the API has them.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Annotation.mt";

// The payload ReflectionDumper sets across the library boundary.
class DumpPayload {
    public constructor() {
    }
}

class DumpLines {
    public string[] items;
    public int count;

    public constructor() {
        this.items = new string[64];
        this.count = 0;
    }

    public function add(string line): void {
        if (this.count == this.items.length) {
            string[] bigger = new string[this.items.length * 2];
            for (int i = 0; i < this.count; i = i + 1) {
                bigger[i] = this.items[i];
            }
            this.items = bigger;
        }
        this.items[this.count] = line;
        this.count = this.count + 1;
    }

    public function printSorted(): void {
        DumpText::sort(this.items, this.count);
        for (int i = 0; i < this.count; i = i + 1) {
            print(this.items[i]);
        }
    }
}

class DumpText {
    // Insertion sort on the first `count` strings, byte order.
    public static function sort(string[] items, int count): void {
        for (int i = 1; i < count; i = i + 1) {
            string key = items[i];
            int j = i - 1;
            while (j >= 0 && compareStrings(items[j], key) > 0) {
                items[j + 1] = items[j];
                j = j - 1;
            }
            items[j + 1] = key;
        }
    }

    public static function join(string[] parts, string separator): string {
        string result = "";
        for (int i = 0; i < parts.length; i = i + 1) {
            if (i > 0) {
                result = result + separator;
            }
            result = result + parts[i];
        }
        return result;
    }

    public static function classNames(Class[] classes): string {
        string[] names = new string[classes.length];
        for (int i = 0; i < classes.length; i = i + 1) {
            names[i] = classes[i].getName();
        }
        return "[" + DumpText::join(names, ",") + "]";
    }

    // "T:Bound1&Bound2" for each type parameter, declaration order.
    public static function typeParameters(Class[] parameters): string {
        string[] parts = new string[parameters.length];
        for (int i = 0; i < parameters.length; i = i + 1) {
            parts[i] = parameters[i].getName() + ":" + DumpText::boundNames(parameters[i].getBounds());
        }
        return "[" + DumpText::join(parts, ",") + "]";
    }

    public static function boundNames(Class[] bounds): string {
        string[] names = new string[bounds.length];
        for (int i = 0; i < bounds.length; i = i + 1) {
            names[i] = bounds[i].getName();
        }
        return DumpText::join(names, "&");
    }

    // "{key=value,...}" with the keys sorted; a null value prints as null.
    public static function annotationValues(Annotation found): string {
        string[] keys = found.getParameterKeys();
        DumpText::sort(keys, keys.length);
        string[] parts = new string[keys.length];
        for (int i = 0; i < keys.length; i = i + 1) {
            string text = "null";
            if (!found.isNull(keys[i])) {
                text = found.getParameter(keys[i]);
            }
            parts[i] = keys[i] + "=" + text;
        }
        return "{" + DumpText::join(parts, ",") + "}";
    }
}

class ReflectionDumper {
    public static function typeNames(): string[] {
        string[] names = new string[18];
        names[0] = "RpNamed";
        names[1] = "RpShape";
        names[2] = "RpContainer";
        names[3] = "RpBase";
        names[4] = "RpSquare";
        names[5] = "RpBox";
        names[6] = "RpVec";
        names[7] = "RpDone";
        names[8] = "RpJob";
        names[9] = "RpPoint";
        names[10] = "RpPerson";
        names[11] = "RpPersonBuilder";
        names[12] = "RpOverloads";
        names[13] = "RpSingleton";
        names[14] = "RpHolder";
        names[15] = "RpUse";
        names[16] = "RpBox<RpSquare>";
        names[17] = "RpBag";
        return names;
    }

    public static function annotationNames(): string[] {
        string[] names = new string[5];
        names[0] = "RpTag";
        names[1] = "RpMarker";
        names[2] = "RpKind";
        names[3] = "Data";
        names[4] = "Builder";
        return names;
    }

    public static function classAnnotations(Class type): string {
        string result = "";
        string[] names = ReflectionDumper::annotationNames();
        for (int i = 0; i < names.length; i = i + 1) {
            Annotation? found = type.getAnnotation(names[i]);
            if (found != null) {
                result = result + names[i] + DumpText::annotationValues(found) + ";";
            }
        }
        return "[" + result + "]";
    }

    public static function fieldAnnotations(Field field): string {
        string result = "";
        string[] names = ReflectionDumper::annotationNames();
        for (int i = 0; i < names.length; i = i + 1) {
            Annotation? found = field.getAnnotation(names[i]);
            if (found != null) {
                result = result + names[i] + DumpText::annotationValues(found) + ";";
            }
        }
        return "[" + result + "]";
    }

    public static function methodAnnotations(Method method): string {
        string result = "";
        string[] names = ReflectionDumper::annotationNames();
        for (int i = 0; i < names.length; i = i + 1) {
            Annotation? found = method.getAnnotation(names[i]);
            if (found != null) {
                result = result + names[i] + DumpText::annotationValues(found) + ";";
            }
        }
        return "[" + result + "]";
    }

    public static function constructorAnnotations(Constructor ctor): string {
        string result = "";
        string[] names = ReflectionDumper::annotationNames();
        for (int i = 0; i < names.length; i = i + 1) {
            Annotation? found = ctor.getAnnotation(names[i]);
            if (found != null) {
                result = result + names[i] + DumpText::annotationValues(found) + ";";
            }
        }
        return "count=" + ctor.getAnnotations().length + "[" + result + "]";
    }

    // "name:type?|annotations" for each parameter, declaration order.
    public static function parameters(Parameter[] parameters): string {
        string[] parts = new string[parameters.length];
        string[] names = ReflectionDumper::annotationNames();
        for (int i = 0; i < parameters.length; i = i + 1) {
            Parameter p = parameters[i];
            string text = p.getName() + ":" + p.getTypeName();
            if (p.isNullable()) {
                text = text + "?";
            }
            text = text + "@" + p.getIndex() + " count=" + p.getAnnotations().length;
            for (int k = 0; k < names.length; k = k + 1) {
                Annotation? found = p.getAnnotation(names[k]);
                if (found != null) {
                    text = text + " " + names[k] + DumpText::annotationValues(found);
                }
            }
            parts[i] = text;
        }
        return "(" + DumpText::join(parts, ", ") + ")";
    }

    public static function dumpHead(DumpLines lines, string name, Class type): void {
        string superName = "-";
        Class? parent = type.getSuperclass();
        if (parent != null) {
            superName = parent.getName();
        }
        lines.add(name + "|head|interface=" + type.isInterface() + " abstract=" + type.isAbstract() +
                  " final=" + type.isFinal() + " value=" + type.isValueClass() + " generic=" + type.isGeneric() +
                  " closed=" + type.isClosed() + " mods=" + type.getModifiers());
        lines.add(name + "|super|" + superName);
        lines.add(name + "|interfaces|" + DumpText::join(type.getInterfaceNames(), ",") + " as " +
                  DumpText::classNames(type.getInterfaces()));
        lines.add(name + "|typeParameters|" + DumpText::typeParameters(type.getTypeParameters()) +
                  " arguments=" + DumpText::classNames(type.getTypeArguments()));
        lines.add(name + "|annotations|count=" + type.getAnnotations().length + ReflectionDumper::classAnnotations(type));
    }

    public static function dumpFields(DumpLines lines, string name, Class type): void {
        Field[] fields = type.getDeclaredFields();
        for (int i = 0; i < fields.length; i = i + 1) {
            Field f = fields[i];
            try {
                lines.add(name + "|field|" + f.getName() + ":" + f.getTypeName() + " class=" + f.getType().getName() +
                          " nullable=" + f.isNullable() + " mods=" + f.getModifiers() +
                          " by=" + f.getDeclaringClass().getName() + " ann=" + ReflectionDumper::fieldAnnotations(f));
            } catch (Exception e) {
                lines.add(name + "|field|" + f.getName() + " threw: " + e.getMessage());
            }
        }
        lines.add(name + "|fields|declared=" + fields.length + " all=" + type.getFields().length);
    }

    public static function dumpConstructors(DumpLines lines, string name, Class type): void {
        Constructor[] ctors = type.getDeclaredConstructors();
        for (int i = 0; i < ctors.length; i = i + 1) {
            Constructor c = ctors[i];
            try {
                lines.add(name + "|ctor|" + ReflectionDumper::parameters(c.getParameters()) + " types=" +
                          DumpText::classNames(c.getParameterTypes()) + " mods=" + c.getModifiers() +
                          " by=" + c.getDeclaringClass().getName() + " ann=" + ReflectionDumper::constructorAnnotations(c));
            } catch (Exception e) {
                lines.add(name + "|ctor|" + c.getParameterCount() + " parameters threw: " + e.getMessage());
            }
        }
    }

    public static function dumpMethods(DumpLines lines, string name, Class type): void {
        Method[] methods = type.getDeclaredMethods();
        for (int i = 0; i < methods.length; i = i + 1) {
            Method m = methods[i];
            string returnText = m.getReturnTypeName();
            if (m.isReturnNullable()) {
                returnText = returnText + "?";
            }
            string head = name + "|method|" + m.getName() + ReflectionDumper::parameters(m.getParameters()) + ":" +
                          returnText + " mods=" + m.getModifiers() + " async=" + m.isAsync() +
                          " synthetic=" + m.isSynthetic() + " generic=" + m.isGeneric() +
                          " by=" + m.getDeclaringClass().getName() + " ann=" + ReflectionDumper::methodAnnotations(m);
            try {
                lines.add(head + " returns=" + m.getReturnType().getName() + " types=" +
                          DumpText::classNames(m.getParameterTypes()) + " typeParameters=" +
                          DumpText::typeParameters(m.getTypeParameters()));
            } catch (Exception e) {
                lines.add(head + " types threw: " + e.getMessage());
            }
        }
        lines.add(name + "|methods|declared=" + methods.length + " all=" + type.getMethods().length);
    }

    // equals/hashCode synthesized for structural equality are hidden from
    // getDeclaredMethods; a lookup by name still finds them.
    public static function dumpProbes(DumpLines lines, string name, Class type): void {
        string equalsText = "missing";
        string hashText = "missing";
        try {
            Method equalsMethod = type.getDeclaredMethod("equals", 1);
            equalsText = "synthetic=" + equalsMethod.isSynthetic();
        } catch (NoSuchMethodException e) {
            equalsText = "missing";
        }
        try {
            Method hashMethod = type.getDeclaredMethod("hashCode", 0);
            hashText = "synthetic=" + hashMethod.isSynthetic();
        } catch (NoSuchMethodException e) {
            hashText = "missing";
        }
        lines.add(name + "|probe|equals/1 " + equalsText + ", hashCode/0 " + hashText);
    }

    public static function dumpType(DumpLines lines, string name): void {
        Class type = Class::forName(name);
        ReflectionDumper::dumpHead(lines, name, type);
        ReflectionDumper::dumpFields(lines, name, type);
        ReflectionDumper::dumpConstructors(lines, name, type);
        ReflectionDumper::dumpMethods(lines, name, type);
        ReflectionDumper::dumpProbes(lines, name, type);
    }

    // MYT-548 AC4: construct, set a field, invoke, read an annotation, across
    // the library boundary in the .mtcLib run. Each step reports its failure
    // instead of ending the dump.
    public static function crossBoundary(): void {
        print("== cross-boundary ==");
        Object? holder = null;
        try {
            holder = Class::forName("RpHolder").getConstructor(0).newInstance(new Object[0]);
            print("newInstance: ok");
        } catch (Exception e) {
            print("newInstance threw: " + e.getMessage());
        }
        if (holder == null) {
            return;
        }
        Object target = holder;
        try {
            Field payload = Class::forName("RpHolder").getField("payload");
            payload.set(target, new DumpPayload());
            print("field set: " + (payload.get(target) != null));
        } catch (Exception e) {
            print("field set threw: " + e.getMessage());
        }
        try {
            print("invoke: " + Class::forName("RpHolder").getMethod("describe", 0).invoke(target, new Object[0]));
        } catch (Exception e) {
            print("invoke threw: " + e.getMessage());
        }
        try {
            Annotation? tag = Class::forName("RpHolder").getAnnotation("RpTag");
            if (tag == null) {
                print("annotation: missing");
            } else {
                print("annotation: " + tag.getParameter("label"));
            }
        } catch (Exception e) {
            print("annotation threw: " + e.getMessage());
        }
        print("getClass: " + target.getClass().getName());
    }

    public static function run(): void {
        DumpLines lines = new DumpLines();
        string[] names = ReflectionDumper::typeNames();
        for (int i = 0; i < names.length; i = i + 1) {
            try {
                ReflectionDumper::dumpType(lines, names[i]);
            } catch (Exception e) {
                lines.add(names[i] + "|threw|" + e.getMessage());
            }
        }
        lines.printSorted();
        ReflectionDumper::crossBoundary();
    }
}
