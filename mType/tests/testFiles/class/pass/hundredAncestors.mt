// MYT-742: a class may have 100 ancestors, Object included. Members, casts and
// the hierarchy checks reach all of them, in whichever order they are declared.
class Up0 {
    public int depth;
    public static int made = 0;
    protected string tag = "root";
    public constructor(int depth) {
        this.depth = depth;
        Up0::made = Up0::made + 1;
    }
    public function name(): string { return this.tag + this.depth; }
    public function rootOnly(int a): int { return a + this.depth; }
    public static function twice(int a): int { return a * 2; }
}
class Up1 extends Up0 { public constructor(int depth) : super(depth + 1) { } }
class Up2 extends Up1 { public constructor(int depth) : super(depth + 1) { } }
class Up3 extends Up2 { public constructor(int depth) : super(depth + 1) { } }
class Up4 extends Up3 { public constructor(int depth) : super(depth + 1) { } }
class Up5 extends Up4 { public constructor(int depth) : super(depth + 1) { } }
class Up6 extends Up5 { public constructor(int depth) : super(depth + 1) { } }
class Up7 extends Up6 { public constructor(int depth) : super(depth + 1) { } }
class Up8 extends Up7 { public constructor(int depth) : super(depth + 1) { } }
class Up9 extends Up8 { public constructor(int depth) : super(depth + 1) { } }
class Up10 extends Up9 { public constructor(int depth) : super(depth + 1) { } }
class Up11 extends Up10 { public constructor(int depth) : super(depth + 1) { } }
class Up12 extends Up11 { public constructor(int depth) : super(depth + 1) { } }
class Up13 extends Up12 { public constructor(int depth) : super(depth + 1) { } }
class Up14 extends Up13 { public constructor(int depth) : super(depth + 1) { } }
class Up15 extends Up14 { public constructor(int depth) : super(depth + 1) { } }
class Up16 extends Up15 { public constructor(int depth) : super(depth + 1) { } }
class Up17 extends Up16 { public constructor(int depth) : super(depth + 1) { } }
class Up18 extends Up17 { public constructor(int depth) : super(depth + 1) { } }
class Up19 extends Up18 { public constructor(int depth) : super(depth + 1) { } }
class Up20 extends Up19 { public constructor(int depth) : super(depth + 1) { } }
class Up21 extends Up20 { public constructor(int depth) : super(depth + 1) { } }
class Up22 extends Up21 { public constructor(int depth) : super(depth + 1) { } }
class Up23 extends Up22 { public constructor(int depth) : super(depth + 1) { } }
class Up24 extends Up23 { public constructor(int depth) : super(depth + 1) { } }
class Up25 extends Up24 { public constructor(int depth) : super(depth + 1) { } }
class Up26 extends Up25 { public constructor(int depth) : super(depth + 1) { } }
class Up27 extends Up26 { public constructor(int depth) : super(depth + 1) { } }
class Up28 extends Up27 { public constructor(int depth) : super(depth + 1) { } }
class Up29 extends Up28 { public constructor(int depth) : super(depth + 1) { } }
class Up30 extends Up29 { public constructor(int depth) : super(depth + 1) { } }
class Up31 extends Up30 { public constructor(int depth) : super(depth + 1) { } }
class Up32 extends Up31 { public constructor(int depth) : super(depth + 1) { } }
class Up33 extends Up32 { public constructor(int depth) : super(depth + 1) { } }
class Up34 extends Up33 { public constructor(int depth) : super(depth + 1) { } }
class Up35 extends Up34 { public constructor(int depth) : super(depth + 1) { } }
class Up36 extends Up35 { public constructor(int depth) : super(depth + 1) { } }
class Up37 extends Up36 { public constructor(int depth) : super(depth + 1) { } }
class Up38 extends Up37 { public constructor(int depth) : super(depth + 1) { } }
class Up39 extends Up38 { public constructor(int depth) : super(depth + 1) { } }
class Up40 extends Up39 { public constructor(int depth) : super(depth + 1) { } }
class Up41 extends Up40 { public constructor(int depth) : super(depth + 1) { } }
class Up42 extends Up41 { public constructor(int depth) : super(depth + 1) { } }
class Up43 extends Up42 { public constructor(int depth) : super(depth + 1) { } }
class Up44 extends Up43 { public constructor(int depth) : super(depth + 1) { } }
class Up45 extends Up44 { public constructor(int depth) : super(depth + 1) { } }
class Up46 extends Up45 { public constructor(int depth) : super(depth + 1) { } }
class Up47 extends Up46 { public constructor(int depth) : super(depth + 1) { } }
class Up48 extends Up47 { public constructor(int depth) : super(depth + 1) { } }
class Up49 extends Up48 { public constructor(int depth) : super(depth + 1) { } }
class Up50 extends Up49 {
    public constructor(int depth) : super(depth + 1) { this.tag = "middle"; }
    @Override
    public function name(): string { return "50:" + super.name(); }
}
class Up51 extends Up50 { public constructor(int depth) : super(depth + 1) { } }
class Up52 extends Up51 { public constructor(int depth) : super(depth + 1) { } }
class Up53 extends Up52 { public constructor(int depth) : super(depth + 1) { } }
class Up54 extends Up53 { public constructor(int depth) : super(depth + 1) { } }
class Up55 extends Up54 { public constructor(int depth) : super(depth + 1) { } }
class Up56 extends Up55 { public constructor(int depth) : super(depth + 1) { } }
class Up57 extends Up56 { public constructor(int depth) : super(depth + 1) { } }
class Up58 extends Up57 { public constructor(int depth) : super(depth + 1) { } }
class Up59 extends Up58 { public constructor(int depth) : super(depth + 1) { } }
class Up60 extends Up59 { public constructor(int depth) : super(depth + 1) { } }
class Up61 extends Up60 { public constructor(int depth) : super(depth + 1) { } }
class Up62 extends Up61 { public constructor(int depth) : super(depth + 1) { } }
class Up63 extends Up62 { public constructor(int depth) : super(depth + 1) { } }
class Up64 extends Up63 { public constructor(int depth) : super(depth + 1) { } }
class Up65 extends Up64 { public constructor(int depth) : super(depth + 1) { } }
class Up66 extends Up65 { public constructor(int depth) : super(depth + 1) { } }
class Up67 extends Up66 { public constructor(int depth) : super(depth + 1) { } }
class Up68 extends Up67 { public constructor(int depth) : super(depth + 1) { } }
class Up69 extends Up68 { public constructor(int depth) : super(depth + 1) { } }
class Up70 extends Up69 { public constructor(int depth) : super(depth + 1) { } }
class Up71 extends Up70 { public constructor(int depth) : super(depth + 1) { } }
class Up72 extends Up71 { public constructor(int depth) : super(depth + 1) { } }
class Up73 extends Up72 { public constructor(int depth) : super(depth + 1) { } }
class Up74 extends Up73 { public constructor(int depth) : super(depth + 1) { } }
class Up75 extends Up74 { public constructor(int depth) : super(depth + 1) { } }
class Up76 extends Up75 { public constructor(int depth) : super(depth + 1) { } }
class Up77 extends Up76 { public constructor(int depth) : super(depth + 1) { } }
class Up78 extends Up77 { public constructor(int depth) : super(depth + 1) { } }
class Up79 extends Up78 { public constructor(int depth) : super(depth + 1) { } }
class Up80 extends Up79 { public constructor(int depth) : super(depth + 1) { } }
class Up81 extends Up80 { public constructor(int depth) : super(depth + 1) { } }
class Up82 extends Up81 { public constructor(int depth) : super(depth + 1) { } }
class Up83 extends Up82 { public constructor(int depth) : super(depth + 1) { } }
class Up84 extends Up83 { public constructor(int depth) : super(depth + 1) { } }
class Up85 extends Up84 { public constructor(int depth) : super(depth + 1) { } }
class Up86 extends Up85 { public constructor(int depth) : super(depth + 1) { } }
class Up87 extends Up86 { public constructor(int depth) : super(depth + 1) { } }
class Up88 extends Up87 { public constructor(int depth) : super(depth + 1) { } }
class Up89 extends Up88 { public constructor(int depth) : super(depth + 1) { } }
class Up90 extends Up89 { public constructor(int depth) : super(depth + 1) { } }
class Up91 extends Up90 { public constructor(int depth) : super(depth + 1) { } }
class Up92 extends Up91 { public constructor(int depth) : super(depth + 1) { } }
class Up93 extends Up92 { public constructor(int depth) : super(depth + 1) { } }
class Up94 extends Up93 { public constructor(int depth) : super(depth + 1) { } }
class Up95 extends Up94 { public constructor(int depth) : super(depth + 1) { } }
class Up96 extends Up95 { public constructor(int depth) : super(depth + 1) { } }
class Up97 extends Up96 { public constructor(int depth) : super(depth + 1) { } }
class Up98 extends Up97 { public constructor(int depth) : super(depth + 1) { } }
class Up99 extends Up98 { public constructor(int depth) : super(depth + 1) { } }

class Down99 extends Down98 { public constructor(int depth) : super(depth + 1) { } }
class Down98 extends Down97 { public constructor(int depth) : super(depth + 1) { } }
class Down97 extends Down96 { public constructor(int depth) : super(depth + 1) { } }
class Down96 extends Down95 { public constructor(int depth) : super(depth + 1) { } }
class Down95 extends Down94 { public constructor(int depth) : super(depth + 1) { } }
class Down94 extends Down93 { public constructor(int depth) : super(depth + 1) { } }
class Down93 extends Down92 { public constructor(int depth) : super(depth + 1) { } }
class Down92 extends Down91 { public constructor(int depth) : super(depth + 1) { } }
class Down91 extends Down90 { public constructor(int depth) : super(depth + 1) { } }
class Down90 extends Down89 { public constructor(int depth) : super(depth + 1) { } }
class Down89 extends Down88 { public constructor(int depth) : super(depth + 1) { } }
class Down88 extends Down87 { public constructor(int depth) : super(depth + 1) { } }
class Down87 extends Down86 { public constructor(int depth) : super(depth + 1) { } }
class Down86 extends Down85 { public constructor(int depth) : super(depth + 1) { } }
class Down85 extends Down84 { public constructor(int depth) : super(depth + 1) { } }
class Down84 extends Down83 { public constructor(int depth) : super(depth + 1) { } }
class Down83 extends Down82 { public constructor(int depth) : super(depth + 1) { } }
class Down82 extends Down81 { public constructor(int depth) : super(depth + 1) { } }
class Down81 extends Down80 { public constructor(int depth) : super(depth + 1) { } }
class Down80 extends Down79 { public constructor(int depth) : super(depth + 1) { } }
class Down79 extends Down78 { public constructor(int depth) : super(depth + 1) { } }
class Down78 extends Down77 { public constructor(int depth) : super(depth + 1) { } }
class Down77 extends Down76 { public constructor(int depth) : super(depth + 1) { } }
class Down76 extends Down75 { public constructor(int depth) : super(depth + 1) { } }
class Down75 extends Down74 { public constructor(int depth) : super(depth + 1) { } }
class Down74 extends Down73 { public constructor(int depth) : super(depth + 1) { } }
class Down73 extends Down72 { public constructor(int depth) : super(depth + 1) { } }
class Down72 extends Down71 { public constructor(int depth) : super(depth + 1) { } }
class Down71 extends Down70 { public constructor(int depth) : super(depth + 1) { } }
class Down70 extends Down69 { public constructor(int depth) : super(depth + 1) { } }
class Down69 extends Down68 { public constructor(int depth) : super(depth + 1) { } }
class Down68 extends Down67 { public constructor(int depth) : super(depth + 1) { } }
class Down67 extends Down66 { public constructor(int depth) : super(depth + 1) { } }
class Down66 extends Down65 { public constructor(int depth) : super(depth + 1) { } }
class Down65 extends Down64 { public constructor(int depth) : super(depth + 1) { } }
class Down64 extends Down63 { public constructor(int depth) : super(depth + 1) { } }
class Down63 extends Down62 { public constructor(int depth) : super(depth + 1) { } }
class Down62 extends Down61 { public constructor(int depth) : super(depth + 1) { } }
class Down61 extends Down60 { public constructor(int depth) : super(depth + 1) { } }
class Down60 extends Down59 { public constructor(int depth) : super(depth + 1) { } }
class Down59 extends Down58 { public constructor(int depth) : super(depth + 1) { } }
class Down58 extends Down57 { public constructor(int depth) : super(depth + 1) { } }
class Down57 extends Down56 { public constructor(int depth) : super(depth + 1) { } }
class Down56 extends Down55 { public constructor(int depth) : super(depth + 1) { } }
class Down55 extends Down54 { public constructor(int depth) : super(depth + 1) { } }
class Down54 extends Down53 { public constructor(int depth) : super(depth + 1) { } }
class Down53 extends Down52 { public constructor(int depth) : super(depth + 1) { } }
class Down52 extends Down51 { public constructor(int depth) : super(depth + 1) { } }
class Down51 extends Down50 { public constructor(int depth) : super(depth + 1) { } }
class Down50 extends Down49 {
    public constructor(int depth) : super(depth + 1) { this.tag = "middle"; }
    @Override
    public function name(): string { return "50:" + super.name(); }
}
class Down49 extends Down48 { public constructor(int depth) : super(depth + 1) { } }
class Down48 extends Down47 { public constructor(int depth) : super(depth + 1) { } }
class Down47 extends Down46 { public constructor(int depth) : super(depth + 1) { } }
class Down46 extends Down45 { public constructor(int depth) : super(depth + 1) { } }
class Down45 extends Down44 { public constructor(int depth) : super(depth + 1) { } }
class Down44 extends Down43 { public constructor(int depth) : super(depth + 1) { } }
class Down43 extends Down42 { public constructor(int depth) : super(depth + 1) { } }
class Down42 extends Down41 { public constructor(int depth) : super(depth + 1) { } }
class Down41 extends Down40 { public constructor(int depth) : super(depth + 1) { } }
class Down40 extends Down39 { public constructor(int depth) : super(depth + 1) { } }
class Down39 extends Down38 { public constructor(int depth) : super(depth + 1) { } }
class Down38 extends Down37 { public constructor(int depth) : super(depth + 1) { } }
class Down37 extends Down36 { public constructor(int depth) : super(depth + 1) { } }
class Down36 extends Down35 { public constructor(int depth) : super(depth + 1) { } }
class Down35 extends Down34 { public constructor(int depth) : super(depth + 1) { } }
class Down34 extends Down33 { public constructor(int depth) : super(depth + 1) { } }
class Down33 extends Down32 { public constructor(int depth) : super(depth + 1) { } }
class Down32 extends Down31 { public constructor(int depth) : super(depth + 1) { } }
class Down31 extends Down30 { public constructor(int depth) : super(depth + 1) { } }
class Down30 extends Down29 { public constructor(int depth) : super(depth + 1) { } }
class Down29 extends Down28 { public constructor(int depth) : super(depth + 1) { } }
class Down28 extends Down27 { public constructor(int depth) : super(depth + 1) { } }
class Down27 extends Down26 { public constructor(int depth) : super(depth + 1) { } }
class Down26 extends Down25 { public constructor(int depth) : super(depth + 1) { } }
class Down25 extends Down24 { public constructor(int depth) : super(depth + 1) { } }
class Down24 extends Down23 { public constructor(int depth) : super(depth + 1) { } }
class Down23 extends Down22 { public constructor(int depth) : super(depth + 1) { } }
class Down22 extends Down21 { public constructor(int depth) : super(depth + 1) { } }
class Down21 extends Down20 { public constructor(int depth) : super(depth + 1) { } }
class Down20 extends Down19 { public constructor(int depth) : super(depth + 1) { } }
class Down19 extends Down18 { public constructor(int depth) : super(depth + 1) { } }
class Down18 extends Down17 { public constructor(int depth) : super(depth + 1) { } }
class Down17 extends Down16 { public constructor(int depth) : super(depth + 1) { } }
class Down16 extends Down15 { public constructor(int depth) : super(depth + 1) { } }
class Down15 extends Down14 { public constructor(int depth) : super(depth + 1) { } }
class Down14 extends Down13 { public constructor(int depth) : super(depth + 1) { } }
class Down13 extends Down12 { public constructor(int depth) : super(depth + 1) { } }
class Down12 extends Down11 { public constructor(int depth) : super(depth + 1) { } }
class Down11 extends Down10 { public constructor(int depth) : super(depth + 1) { } }
class Down10 extends Down9 { public constructor(int depth) : super(depth + 1) { } }
class Down9 extends Down8 { public constructor(int depth) : super(depth + 1) { } }
class Down8 extends Down7 { public constructor(int depth) : super(depth + 1) { } }
class Down7 extends Down6 { public constructor(int depth) : super(depth + 1) { } }
class Down6 extends Down5 { public constructor(int depth) : super(depth + 1) { } }
class Down5 extends Down4 { public constructor(int depth) : super(depth + 1) { } }
class Down4 extends Down3 { public constructor(int depth) : super(depth + 1) { } }
class Down3 extends Down2 { public constructor(int depth) : super(depth + 1) { } }
class Down2 extends Down1 { public constructor(int depth) : super(depth + 1) { } }
class Down1 extends Down0 { public constructor(int depth) : super(depth + 1) { } }
class Down0 {
    public int depth;
    public static int made = 0;
    protected string tag = "root";
    public constructor(int depth) {
        this.depth = depth;
        Down0::made = Down0::made + 1;
    }
    public function name(): string { return this.tag + this.depth; }
    public function rootOnly(int a): int { return a + this.depth; }
    public static function twice(int a): int { return a * 2; }
}

Up99 lastUp = new Up99(0);
print(lastUp.depth);
print(lastUp.name());
print(lastUp.rootOnly(1));
print(Up99::twice(4));
print(Up99::made);
print(lastUp isClassOf Up0);
print(lastUp isClassOf Up50);
print(new Up49(0) isClassOf Up50);
Up0 rootUp = lastUp;
print(rootUp.name());
Object anyUp = lastUp;
print(((Up25) anyUp).rootOnly(1));
lastUp.depth = 7;
print(rootUp.depth);

Down99 lastDown = new Down99(0);
print(lastDown.depth);
print(lastDown.name());
print(lastDown.rootOnly(1));
print(Down99::twice(4));
print(Down99::made);
print(lastDown isClassOf Down0);
print(lastDown isClassOf Down50);
print(new Down49(0) isClassOf Down50);
Down0 rootDown = lastDown;
print(rootDown.name());
Object anyDown = lastDown;
print(((Down25) anyDown).rootOnly(1));
lastDown.depth = 7;
print(rootDown.depth);
