// MYT-742: the mirrors see the members of all 100 ancestors a class may have.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

@Inherited
annotation Rooted { string by = "nobody"; }

@Rooted(by = "R0")
class R0 {
    public int first = 1;
    protected int[] numbers = [1, 2];
    public constructor() { }
    public function hello(): string { return "hello from R0"; }
}
class R1 extends R0 { }
class R2 extends R1 { }
class R3 extends R2 { }
class R4 extends R3 { }
class R5 extends R4 { }
class R6 extends R5 { }
class R7 extends R6 { }
class R8 extends R7 { }
class R9 extends R8 { }
class R10 extends R9 { }
class R11 extends R10 { }
class R12 extends R11 { }
class R13 extends R12 { }
class R14 extends R13 { }
class R15 extends R14 { }
class R16 extends R15 { }
class R17 extends R16 { }
class R18 extends R17 { }
class R19 extends R18 { }
class R20 extends R19 { }
class R21 extends R20 { }
class R22 extends R21 { }
class R23 extends R22 { }
class R24 extends R23 { }
class R25 extends R24 { }
class R26 extends R25 { }
class R27 extends R26 { }
class R28 extends R27 { }
class R29 extends R28 { }
class R30 extends R29 { }
class R31 extends R30 { }
class R32 extends R31 { }
class R33 extends R32 { }
class R34 extends R33 { }
class R35 extends R34 { }
class R36 extends R35 { }
class R37 extends R36 { }
class R38 extends R37 { }
class R39 extends R38 { }
class R40 extends R39 { }
class R41 extends R40 { }
class R42 extends R41 { }
class R43 extends R42 { }
class R44 extends R43 { }
class R45 extends R44 { }
class R46 extends R45 { }
class R47 extends R46 { }
class R48 extends R47 { }
class R49 extends R48 { }
class R50 extends R49 { }
class R51 extends R50 { }
class R52 extends R51 { }
class R53 extends R52 { }
class R54 extends R53 { }
class R55 extends R54 { }
class R56 extends R55 { }
class R57 extends R56 { }
class R58 extends R57 { }
class R59 extends R58 { }
class R60 extends R59 { }
class R61 extends R60 { }
class R62 extends R61 { }
class R63 extends R62 { }
class R64 extends R63 { }
class R65 extends R64 { }
class R66 extends R65 { }
class R67 extends R66 { }
class R68 extends R67 { }
class R69 extends R68 { }
class R70 extends R69 { }
class R71 extends R70 { }
class R72 extends R71 { }
class R73 extends R72 { }
class R74 extends R73 { }
class R75 extends R74 { }
class R76 extends R75 { }
class R77 extends R76 { }
class R78 extends R77 { }
class R79 extends R78 { }
class R80 extends R79 { }
class R81 extends R80 { }
class R82 extends R81 { }
class R83 extends R82 { }
class R84 extends R83 { }
class R85 extends R84 { }
class R86 extends R85 { }
class R87 extends R86 { }
class R88 extends R87 { }
class R89 extends R88 { }
class R90 extends R89 { }
class R91 extends R90 { }
class R92 extends R91 { }
class R93 extends R92 { }
class R94 extends R93 { }
class R95 extends R94 { }
class R96 extends R95 { }
class R97 extends R96 { }
class R98 extends R97 { }
class R99 extends R98 { }

Class last = Class::forName("R99");
Method hello = last.getMethod("hello", 0);
print(hello.getDeclaringClass().getName());
Object made = last.newInstance();
print(((R99) made).hello());
Field first = last.getField("first");
print(first.getDeclaringClass().getName() + " " + (Int) first.get(made));
print(last.getFields().length);
print(last.hasAnnotation("Rooted"));
print(Class::forName("R0").isAssignableFrom(last));
print(Class::forName("R0").isInstance(made));
print(last.isAssignableFrom(Class::forName("R98")));
