// MYT-742: `super` finds fields and methods of an ancestor however far up, and a
// generic type is known as each of its supertypes.
class Apple { public int grams = 3; }
interface Shelf0<T> { function first(): T; }
interface Shelf1<T> extends Shelf0<T> { }
interface Shelf2<T> extends Shelf1<T> { }
interface Shelf3<T> extends Shelf2<T> { }
interface Shelf4<T> extends Shelf3<T> { }
interface Shelf5<T> extends Shelf4<T> { }
interface Shelf6<T> extends Shelf5<T> { }
interface Shelf7<T> extends Shelf6<T> { }
interface Shelf8<T> extends Shelf7<T> { }
interface Shelf9<T> extends Shelf8<T> { }
interface Shelf10<T> extends Shelf9<T> { }
interface Shelf11<T> extends Shelf10<T> { }
interface Shelf12<T> extends Shelf11<T> { }
interface Shelf13<T> extends Shelf12<T> { }
interface Shelf14<T> extends Shelf13<T> { }
interface Shelf15<T> extends Shelf14<T> { }
interface Shelf16<T> extends Shelf15<T> { }
interface Shelf17<T> extends Shelf16<T> { }
interface Shelf18<T> extends Shelf17<T> { }
interface Shelf19<T> extends Shelf18<T> { }
interface Shelf20<T> extends Shelf19<T> { }
interface Shelf21<T> extends Shelf20<T> { }
interface Shelf22<T> extends Shelf21<T> { }
interface Shelf23<T> extends Shelf22<T> { }
interface Shelf24<T> extends Shelf23<T> { }
interface Shelf25<T> extends Shelf24<T> { }
interface Shelf26<T> extends Shelf25<T> { }
interface Shelf27<T> extends Shelf26<T> { }
interface Shelf28<T> extends Shelf27<T> { }
interface Shelf29<T> extends Shelf28<T> { }
interface Shelf30<T> extends Shelf29<T> { }
interface Shelf31<T> extends Shelf30<T> { }
interface Shelf32<T> extends Shelf31<T> { }
interface Shelf33<T> extends Shelf32<T> { }
interface Shelf34<T> extends Shelf33<T> { }
interface Shelf35<T> extends Shelf34<T> { }
interface Shelf36<T> extends Shelf35<T> { }
interface Shelf37<T> extends Shelf36<T> { }
interface Shelf38<T> extends Shelf37<T> { }
interface Shelf39<T> extends Shelf38<T> { }
interface Shelf40<T> extends Shelf39<T> { }
interface Shelf41<T> extends Shelf40<T> { }
interface Shelf42<T> extends Shelf41<T> { }
interface Shelf43<T> extends Shelf42<T> { }
interface Shelf44<T> extends Shelf43<T> { }
interface Shelf45<T> extends Shelf44<T> { }
interface Shelf46<T> extends Shelf45<T> { }
interface Shelf47<T> extends Shelf46<T> { }
interface Shelf48<T> extends Shelf47<T> { }
interface Shelf49<T> extends Shelf48<T> { }
interface Shelf50<T> extends Shelf49<T> { }
interface Shelf51<T> extends Shelf50<T> { }
interface Shelf52<T> extends Shelf51<T> { }
interface Shelf53<T> extends Shelf52<T> { }
interface Shelf54<T> extends Shelf53<T> { }
interface Shelf55<T> extends Shelf54<T> { }
interface Shelf56<T> extends Shelf55<T> { }
interface Shelf57<T> extends Shelf56<T> { }
interface Shelf58<T> extends Shelf57<T> { }
interface Shelf59<T> extends Shelf58<T> { }
interface Shelf60<T> extends Shelf59<T> { }
abstract class Crate0<T> implements Shelf60<T> {
    protected int size = 5;
    public function count(): int { return this.size; }
    public abstract function first(): T;
}
abstract class Crate1<T> extends Crate0<T> { }
abstract class Crate2<T> extends Crate1<T> { }
abstract class Crate3<T> extends Crate2<T> { }
abstract class Crate4<T> extends Crate3<T> { }
abstract class Crate5<T> extends Crate4<T> { }
abstract class Crate6<T> extends Crate5<T> { }
abstract class Crate7<T> extends Crate6<T> { }
abstract class Crate8<T> extends Crate7<T> { }
abstract class Crate9<T> extends Crate8<T> { }
abstract class Crate10<T> extends Crate9<T> { }
abstract class Crate11<T> extends Crate10<T> { }
abstract class Crate12<T> extends Crate11<T> { }
abstract class Crate13<T> extends Crate12<T> { }
abstract class Crate14<T> extends Crate13<T> { }
abstract class Crate15<T> extends Crate14<T> { }
abstract class Crate16<T> extends Crate15<T> { }
abstract class Crate17<T> extends Crate16<T> { }
abstract class Crate18<T> extends Crate17<T> { }
abstract class Crate19<T> extends Crate18<T> { }
abstract class Crate20<T> extends Crate19<T> { }
abstract class Crate21<T> extends Crate20<T> { }
abstract class Crate22<T> extends Crate21<T> { }
abstract class Crate23<T> extends Crate22<T> { }
abstract class Crate24<T> extends Crate23<T> { }
abstract class Crate25<T> extends Crate24<T> { }
abstract class Crate26<T> extends Crate25<T> { }
abstract class Crate27<T> extends Crate26<T> { }
abstract class Crate28<T> extends Crate27<T> { }
abstract class Crate29<T> extends Crate28<T> { }
abstract class Crate30<T> extends Crate29<T> { }
abstract class Crate31<T> extends Crate30<T> { }
abstract class Crate32<T> extends Crate31<T> { }
abstract class Crate33<T> extends Crate32<T> { }
abstract class Crate34<T> extends Crate33<T> { }
abstract class Crate35<T> extends Crate34<T> { }
abstract class Crate36<T> extends Crate35<T> { }
abstract class Crate37<T> extends Crate36<T> { }
abstract class Crate38<T> extends Crate37<T> { }
abstract class Crate39<T> extends Crate38<T> { }
abstract class Crate40<T> extends Crate39<T> { }
abstract class Crate41<T> extends Crate40<T> { }
abstract class Crate42<T> extends Crate41<T> { }
abstract class Crate43<T> extends Crate42<T> { }
abstract class Crate44<T> extends Crate43<T> { }
abstract class Crate45<T> extends Crate44<T> { }
abstract class Crate46<T> extends Crate45<T> { }
abstract class Crate47<T> extends Crate46<T> { }
abstract class Crate48<T> extends Crate47<T> { }
abstract class Crate49<T> extends Crate48<T> { }
abstract class Crate50<T> extends Crate49<T> { }
abstract class Crate51<T> extends Crate50<T> { }
abstract class Crate52<T> extends Crate51<T> { }
abstract class Crate53<T> extends Crate52<T> { }
abstract class Crate54<T> extends Crate53<T> { }
abstract class Crate55<T> extends Crate54<T> { }
abstract class Crate56<T> extends Crate55<T> { }
abstract class Crate57<T> extends Crate56<T> { }
abstract class Crate58<T> extends Crate57<T> { }
abstract class Crate59<T> extends Crate58<T> { }
abstract class Crate60<T> extends Crate59<T> { }
abstract class Crate61<T> extends Crate60<T> { }
abstract class Crate62<T> extends Crate61<T> { }
abstract class Crate63<T> extends Crate62<T> { }
abstract class Crate64<T> extends Crate63<T> { }
abstract class Crate65<T> extends Crate64<T> { }
abstract class Crate66<T> extends Crate65<T> { }
abstract class Crate67<T> extends Crate66<T> { }
abstract class Crate68<T> extends Crate67<T> { }
abstract class Crate69<T> extends Crate68<T> { }
abstract class Crate70<T> extends Crate69<T> { }
class Box extends Crate70<Apple> {
    protected int size = 1;
    @Override public function count(): int {
        super.size = super.size + 1;
        return super.count() * 100 + super.size * 10 + this.size;
    }
    @Override public function first(): Apple { return new Apple(); }
}
function firstOf(Shelf0<Apple> shelf): int { return shelf.first().grams; }
function countOf(Crate0<Apple> crate): int { return crate.count(); }

Box box = new Box();
print(countOf(box));
print(firstOf(box));
print(box isClassOf Shelf0<Apple>);
print(box isClassOf Crate0<Apple>);
Object any = box;
print(((Shelf0<Apple>) any).first().grams);
int sum = 0;
for (int i = 0; i < 3000; i++) { sum += countOf(box) % 7 + firstOf(box); }
print(sum);
