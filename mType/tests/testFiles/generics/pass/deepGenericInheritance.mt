// MYT-742: a type argument is followed through every ancestor a class may have.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class G0<T> {
    protected T held;
    public constructor(T held) { this.held = held; }
    public function get(): T { return this.held; }
    public function set(T next): void { this.held = next; }
}
class G1<T> extends G0<T> { public constructor(T held) : super(held) { } }
class G2<T> extends G1<T> { public constructor(T held) : super(held) { } }
class G3<T> extends G2<T> { public constructor(T held) : super(held) { } }
class G4<T> extends G3<T> { public constructor(T held) : super(held) { } }
class G5<T> extends G4<T> { public constructor(T held) : super(held) { } }
class G6<T> extends G5<T> { public constructor(T held) : super(held) { } }
class G7<T> extends G6<T> { public constructor(T held) : super(held) { } }
class G8<T> extends G7<T> { public constructor(T held) : super(held) { } }
class G9<T> extends G8<T> { public constructor(T held) : super(held) { } }
class G10<T> extends G9<T> { public constructor(T held) : super(held) { } }
class G11<T> extends G10<T> { public constructor(T held) : super(held) { } }
class G12<T> extends G11<T> { public constructor(T held) : super(held) { } }
class G13<T> extends G12<T> { public constructor(T held) : super(held) { } }
class G14<T> extends G13<T> { public constructor(T held) : super(held) { } }
class G15<T> extends G14<T> { public constructor(T held) : super(held) { } }
class G16<T> extends G15<T> { public constructor(T held) : super(held) { } }
class G17<T> extends G16<T> { public constructor(T held) : super(held) { } }
class G18<T> extends G17<T> { public constructor(T held) : super(held) { } }
class G19<T> extends G18<T> { public constructor(T held) : super(held) { } }
class G20<T> extends G19<T> { public constructor(T held) : super(held) { } }
class G21<T> extends G20<T> { public constructor(T held) : super(held) { } }
class G22<T> extends G21<T> { public constructor(T held) : super(held) { } }
class G23<T> extends G22<T> { public constructor(T held) : super(held) { } }
class G24<T> extends G23<T> { public constructor(T held) : super(held) { } }
class G25<T> extends G24<T> { public constructor(T held) : super(held) { } }
class G26<T> extends G25<T> { public constructor(T held) : super(held) { } }
class G27<T> extends G26<T> { public constructor(T held) : super(held) { } }
class G28<T> extends G27<T> { public constructor(T held) : super(held) { } }
class G29<T> extends G28<T> { public constructor(T held) : super(held) { } }
class G30<T> extends G29<T> { public constructor(T held) : super(held) { } }
class G31<T> extends G30<T> { public constructor(T held) : super(held) { } }
class G32<T> extends G31<T> { public constructor(T held) : super(held) { } }
class G33<T> extends G32<T> { public constructor(T held) : super(held) { } }
class G34<T> extends G33<T> { public constructor(T held) : super(held) { } }
class G35<T> extends G34<T> { public constructor(T held) : super(held) { } }
class G36<T> extends G35<T> { public constructor(T held) : super(held) { } }
class G37<T> extends G36<T> { public constructor(T held) : super(held) { } }
class G38<T> extends G37<T> { public constructor(T held) : super(held) { } }
class G39<T> extends G38<T> { public constructor(T held) : super(held) { } }
class G40<T> extends G39<T> { public constructor(T held) : super(held) { } }
class G41<T> extends G40<T> { public constructor(T held) : super(held) { } }
class G42<T> extends G41<T> { public constructor(T held) : super(held) { } }
class G43<T> extends G42<T> { public constructor(T held) : super(held) { } }
class G44<T> extends G43<T> { public constructor(T held) : super(held) { } }
class G45<T> extends G44<T> { public constructor(T held) : super(held) { } }
class G46<T> extends G45<T> { public constructor(T held) : super(held) { } }
class G47<T> extends G46<T> { public constructor(T held) : super(held) { } }
class G48<T> extends G47<T> { public constructor(T held) : super(held) { } }
class G49<T> extends G48<T> { public constructor(T held) : super(held) { } }
class G50<T> extends G49<T> { public constructor(T held) : super(held) { } }
class G51<T> extends G50<T> { public constructor(T held) : super(held) { } }
class G52<T> extends G51<T> { public constructor(T held) : super(held) { } }
class G53<T> extends G52<T> { public constructor(T held) : super(held) { } }
class G54<T> extends G53<T> { public constructor(T held) : super(held) { } }
class G55<T> extends G54<T> { public constructor(T held) : super(held) { } }
class G56<T> extends G55<T> { public constructor(T held) : super(held) { } }
class G57<T> extends G56<T> { public constructor(T held) : super(held) { } }
class G58<T> extends G57<T> { public constructor(T held) : super(held) { } }
class G59<T> extends G58<T> { public constructor(T held) : super(held) { } }
class G60<T> extends G59<T> { public constructor(T held) : super(held) { } }
class G61<T> extends G60<T> { public constructor(T held) : super(held) { } }
class G62<T> extends G61<T> { public constructor(T held) : super(held) { } }
class G63<T> extends G62<T> { public constructor(T held) : super(held) { } }
class G64<T> extends G63<T> { public constructor(T held) : super(held) { } }
class G65<T> extends G64<T> { public constructor(T held) : super(held) { } }
class G66<T> extends G65<T> { public constructor(T held) : super(held) { } }
class G67<T> extends G66<T> { public constructor(T held) : super(held) { } }
class G68<T> extends G67<T> { public constructor(T held) : super(held) { } }
class G69<T> extends G68<T> { public constructor(T held) : super(held) { } }
class G70<T> extends G69<T> { public constructor(T held) : super(held) { } }
class G71<T> extends G70<T> { public constructor(T held) : super(held) { } }
class G72<T> extends G71<T> { public constructor(T held) : super(held) { } }
class G73<T> extends G72<T> { public constructor(T held) : super(held) { } }
class G74<T> extends G73<T> { public constructor(T held) : super(held) { } }
class G75<T> extends G74<T> { public constructor(T held) : super(held) { } }
class G76<T> extends G75<T> { public constructor(T held) : super(held) { } }
class G77<T> extends G76<T> { public constructor(T held) : super(held) { } }
class G78<T> extends G77<T> { public constructor(T held) : super(held) { } }
class G79<T> extends G78<T> { public constructor(T held) : super(held) { } }
class G80<T> extends G79<T> { public constructor(T held) : super(held) { } }
class G81<T> extends G80<T> { public constructor(T held) : super(held) { } }
class G82<T> extends G81<T> { public constructor(T held) : super(held) { } }
class G83<T> extends G82<T> { public constructor(T held) : super(held) { } }
class G84<T> extends G83<T> { public constructor(T held) : super(held) { } }
class G85<T> extends G84<T> { public constructor(T held) : super(held) { } }
class G86<T> extends G85<T> { public constructor(T held) : super(held) { } }
class G87<T> extends G86<T> { public constructor(T held) : super(held) { } }
class G88<T> extends G87<T> { public constructor(T held) : super(held) { } }
class G89<T> extends G88<T> { public constructor(T held) : super(held) { } }
class G90<T> extends G89<T> { public constructor(T held) : super(held) { } }
class G91<T> extends G90<T> { public constructor(T held) : super(held) { } }
class G92<T> extends G91<T> { public constructor(T held) : super(held) { } }
class G93<T> extends G92<T> { public constructor(T held) : super(held) { } }
class G94<T> extends G93<T> { public constructor(T held) : super(held) { } }
class G95<T> extends G94<T> { public constructor(T held) : super(held) { } }
class G96<T> extends G95<T> { public constructor(T held) : super(held) { } }
class G97<T> extends G96<T> { public constructor(T held) : super(held) { } }
class G98<T> extends G97<T> { public constructor(T held) : super(held) { } }
class Closed extends G98<Int> { public constructor() : super(new Int(5)) { } }

interface Source0<T> { function next(T last): T; }
interface Source1<T> extends Source0<T> { }
interface Source2<T> extends Source1<T> { }
interface Source3<T> extends Source2<T> { }
interface Source4<T> extends Source3<T> { }
interface Source5<T> extends Source4<T> { }
interface Source6<T> extends Source5<T> { }
interface Source7<T> extends Source6<T> { }
interface Source8<T> extends Source7<T> { }
interface Source9<T> extends Source8<T> { }
interface Source10<T> extends Source9<T> { }
interface Source11<T> extends Source10<T> { }
interface Source12<T> extends Source11<T> { }
interface Source13<T> extends Source12<T> { }
interface Source14<T> extends Source13<T> { }
interface Source15<T> extends Source14<T> { }
interface Source16<T> extends Source15<T> { }
interface Source17<T> extends Source16<T> { }
interface Source18<T> extends Source17<T> { }
interface Source19<T> extends Source18<T> { }
interface Source20<T> extends Source19<T> { }
interface Source21<T> extends Source20<T> { }
interface Source22<T> extends Source21<T> { }
interface Source23<T> extends Source22<T> { }
interface Source24<T> extends Source23<T> { }
interface Source25<T> extends Source24<T> { }
interface Source26<T> extends Source25<T> { }
interface Source27<T> extends Source26<T> { }
interface Source28<T> extends Source27<T> { }
interface Source29<T> extends Source28<T> { }
interface Source30<T> extends Source29<T> { }
interface Source31<T> extends Source30<T> { }
interface Source32<T> extends Source31<T> { }
interface Source33<T> extends Source32<T> { }
interface Source34<T> extends Source33<T> { }
interface Source35<T> extends Source34<T> { }
interface Source36<T> extends Source35<T> { }
interface Source37<T> extends Source36<T> { }
interface Source38<T> extends Source37<T> { }
interface Source39<T> extends Source38<T> { }
interface Source40<T> extends Source39<T> { }
interface Source41<T> extends Source40<T> { }
interface Source42<T> extends Source41<T> { }
interface Source43<T> extends Source42<T> { }
interface Source44<T> extends Source43<T> { }
interface Source45<T> extends Source44<T> { }
interface Source46<T> extends Source45<T> { }
interface Source47<T> extends Source46<T> { }
interface Source48<T> extends Source47<T> { }
interface Source49<T> extends Source48<T> { }
interface Source50<T> extends Source49<T> { }
interface Source51<T> extends Source50<T> { }
interface Source52<T> extends Source51<T> { }
interface Source53<T> extends Source52<T> { }
interface Source54<T> extends Source53<T> { }
interface Source55<T> extends Source54<T> { }
interface Source56<T> extends Source55<T> { }
interface Source57<T> extends Source56<T> { }
interface Source58<T> extends Source57<T> { }
interface Source59<T> extends Source58<T> { }
interface Source60<T> extends Source59<T> { }
interface Source61<T> extends Source60<T> { }
interface Source62<T> extends Source61<T> { }
interface Source63<T> extends Source62<T> { }
interface Source64<T> extends Source63<T> { }
interface Source65<T> extends Source64<T> { }
interface Source66<T> extends Source65<T> { }
interface Source67<T> extends Source66<T> { }
interface Source68<T> extends Source67<T> { }
interface Source69<T> extends Source68<T> { }
interface Source70<T> extends Source69<T> { }
interface Source71<T> extends Source70<T> { }
interface Source72<T> extends Source71<T> { }
interface Source73<T> extends Source72<T> { }
interface Source74<T> extends Source73<T> { }
interface Source75<T> extends Source74<T> { }
interface Source76<T> extends Source75<T> { }
interface Source77<T> extends Source76<T> { }
interface Source78<T> extends Source77<T> { }
interface Source79<T> extends Source78<T> { }
interface Source80<T> extends Source79<T> { }
interface Source81<T> extends Source80<T> { }
interface Source82<T> extends Source81<T> { }
interface Source83<T> extends Source82<T> { }
interface Source84<T> extends Source83<T> { }
interface Source85<T> extends Source84<T> { }
interface Source86<T> extends Source85<T> { }
interface Source87<T> extends Source86<T> { }
interface Source88<T> extends Source87<T> { }
interface Source89<T> extends Source88<T> { }
interface Source90<T> extends Source89<T> { }
interface Source91<T> extends Source90<T> { }
interface Source92<T> extends Source91<T> { }
interface Source93<T> extends Source92<T> { }
interface Source94<T> extends Source93<T> { }
interface Source95<T> extends Source94<T> { }
interface Source96<T> extends Source95<T> { }
interface Source97<T> extends Source96<T> { }
interface Source98<T> extends Source97<T> { }
interface Source99<T> extends Source98<T> { }
interface Texts extends Source99<String> { }
class Repeat implements Texts {
    public function next(String last): String { return new String(last.toString() + "!"); }
}

G98<String> text = new G98<String>(new String("a"));
print(text.get().length());
text.set(new String("abc"));
print(text.get().length());
G0<String> up = text;
print(up.get().toString());
Closed closed = new Closed();
Int five = closed.get();
print(five.getValue() + 1);
G0<Int> base = closed;
print(base.get().getValue() + 2);
Object any = closed;
print(any isClassOf G40);

Texts texts = new Repeat();
Source0<String> source = texts;
print(source.next(new String("x")).toString());
