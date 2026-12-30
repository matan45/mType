// MYT-742: an interface may have 100 levels above it, any number of parents,
// and parents that meet again further up.
interface Deep0 { function f(): int; }
interface Deep1 extends Deep0 { }
interface Deep2 extends Deep1 { }
interface Deep3 extends Deep2 { }
interface Deep4 extends Deep3 { }
interface Deep5 extends Deep4 { }
interface Deep6 extends Deep5 { }
interface Deep7 extends Deep6 { }
interface Deep8 extends Deep7 { }
interface Deep9 extends Deep8 { }
interface Deep10 extends Deep9 { }
interface Deep11 extends Deep10 { }
interface Deep12 extends Deep11 { }
interface Deep13 extends Deep12 { }
interface Deep14 extends Deep13 { }
interface Deep15 extends Deep14 { }
interface Deep16 extends Deep15 { }
interface Deep17 extends Deep16 { }
interface Deep18 extends Deep17 { }
interface Deep19 extends Deep18 { }
interface Deep20 extends Deep19 { }
interface Deep21 extends Deep20 { }
interface Deep22 extends Deep21 { }
interface Deep23 extends Deep22 { }
interface Deep24 extends Deep23 { }
interface Deep25 extends Deep24 { }
interface Deep26 extends Deep25 { }
interface Deep27 extends Deep26 { }
interface Deep28 extends Deep27 { }
interface Deep29 extends Deep28 { }
interface Deep30 extends Deep29 { }
interface Deep31 extends Deep30 { }
interface Deep32 extends Deep31 { }
interface Deep33 extends Deep32 { }
interface Deep34 extends Deep33 { }
interface Deep35 extends Deep34 { }
interface Deep36 extends Deep35 { }
interface Deep37 extends Deep36 { }
interface Deep38 extends Deep37 { }
interface Deep39 extends Deep38 { }
interface Deep40 extends Deep39 { }
interface Deep41 extends Deep40 { }
interface Deep42 extends Deep41 { }
interface Deep43 extends Deep42 { }
interface Deep44 extends Deep43 { }
interface Deep45 extends Deep44 { }
interface Deep46 extends Deep45 { }
interface Deep47 extends Deep46 { }
interface Deep48 extends Deep47 { }
interface Deep49 extends Deep48 { }
interface Deep50 extends Deep49 { }
interface Deep51 extends Deep50 { }
interface Deep52 extends Deep51 { }
interface Deep53 extends Deep52 { }
interface Deep54 extends Deep53 { }
interface Deep55 extends Deep54 { }
interface Deep56 extends Deep55 { }
interface Deep57 extends Deep56 { }
interface Deep58 extends Deep57 { }
interface Deep59 extends Deep58 { }
interface Deep60 extends Deep59 { }
interface Deep61 extends Deep60 { }
interface Deep62 extends Deep61 { }
interface Deep63 extends Deep62 { }
interface Deep64 extends Deep63 { }
interface Deep65 extends Deep64 { }
interface Deep66 extends Deep65 { }
interface Deep67 extends Deep66 { }
interface Deep68 extends Deep67 { }
interface Deep69 extends Deep68 { }
interface Deep70 extends Deep69 { }
interface Deep71 extends Deep70 { }
interface Deep72 extends Deep71 { }
interface Deep73 extends Deep72 { }
interface Deep74 extends Deep73 { }
interface Deep75 extends Deep74 { }
interface Deep76 extends Deep75 { }
interface Deep77 extends Deep76 { }
interface Deep78 extends Deep77 { }
interface Deep79 extends Deep78 { }
interface Deep80 extends Deep79 { }
interface Deep81 extends Deep80 { }
interface Deep82 extends Deep81 { }
interface Deep83 extends Deep82 { }
interface Deep84 extends Deep83 { }
interface Deep85 extends Deep84 { }
interface Deep86 extends Deep85 { }
interface Deep87 extends Deep86 { }
interface Deep88 extends Deep87 { }
interface Deep89 extends Deep88 { }
interface Deep90 extends Deep89 { }
interface Deep91 extends Deep90 { }
interface Deep92 extends Deep91 { }
interface Deep93 extends Deep92 { }
interface Deep94 extends Deep93 { }
interface Deep95 extends Deep94 { }
interface Deep96 extends Deep95 { }
interface Deep97 extends Deep96 { }
interface Deep98 extends Deep97 { }
interface Deep99 extends Deep98 { }
interface Deep100 extends Deep99 { }
class DeepImpl implements Deep100 { public function f(): int { return 100; } }

interface Wide0 { function w0(): int; }
interface Wide1 { function w1(): int; }
interface Wide2 { function w2(): int; }
interface Wide3 { function w3(): int; }
interface Wide4 { function w4(): int; }
interface Wide5 { function w5(): int; }
interface Wide6 { function w6(): int; }
interface Wide7 { function w7(): int; }
interface Wide8 { function w8(): int; }
interface Wide9 { function w9(): int; }
interface Wide10 { function w10(): int; }
interface Wide11 { function w11(): int; }
interface Wide12 { function w12(): int; }
interface Wide13 { function w13(): int; }
interface Wide14 { function w14(): int; }
interface Wide15 { function w15(): int; }
interface Wide16 { function w16(): int; }
interface Wide17 { function w17(): int; }
interface Wide18 { function w18(): int; }
interface Wide19 { function w19(): int; }
interface Wide20 { function w20(): int; }
interface Wide21 { function w21(): int; }
interface Wide22 { function w22(): int; }
interface Wide23 { function w23(): int; }
interface Wide24 { function w24(): int; }
interface Wide25 { function w25(): int; }
interface Wide26 { function w26(): int; }
interface Wide27 { function w27(): int; }
interface Wide28 { function w28(): int; }
interface Wide29 { function w29(): int; }
interface Wide30 { function w30(): int; }
interface Wide31 { function w31(): int; }
interface Wide32 { function w32(): int; }
interface Wide33 { function w33(): int; }
interface Wide34 { function w34(): int; }
interface Wide35 { function w35(): int; }
interface Wide36 { function w36(): int; }
interface Wide37 { function w37(): int; }
interface Wide38 { function w38(): int; }
interface Wide39 { function w39(): int; }
interface AllWide extends Wide0, Wide1, Wide2, Wide3, Wide4, Wide5, Wide6, Wide7, Wide8, Wide9, Wide10, Wide11, Wide12, Wide13, Wide14, Wide15, Wide16, Wide17, Wide18, Wide19, Wide20, Wide21, Wide22, Wide23, Wide24, Wide25, Wide26, Wide27, Wide28, Wide29, Wide30, Wide31, Wide32, Wide33, Wide34, Wide35, Wide36, Wide37, Wide38, Wide39 { }
class WideImpl implements AllWide {
    public function w0(): int { return 0; }
    public function w1(): int { return 1; }
    public function w2(): int { return 2; }
    public function w3(): int { return 3; }
    public function w4(): int { return 4; }
    public function w5(): int { return 5; }
    public function w6(): int { return 6; }
    public function w7(): int { return 7; }
    public function w8(): int { return 8; }
    public function w9(): int { return 9; }
    public function w10(): int { return 10; }
    public function w11(): int { return 11; }
    public function w12(): int { return 12; }
    public function w13(): int { return 13; }
    public function w14(): int { return 14; }
    public function w15(): int { return 15; }
    public function w16(): int { return 16; }
    public function w17(): int { return 17; }
    public function w18(): int { return 18; }
    public function w19(): int { return 19; }
    public function w20(): int { return 20; }
    public function w21(): int { return 21; }
    public function w22(): int { return 22; }
    public function w23(): int { return 23; }
    public function w24(): int { return 24; }
    public function w25(): int { return 25; }
    public function w26(): int { return 26; }
    public function w27(): int { return 27; }
    public function w28(): int { return 28; }
    public function w29(): int { return 29; }
    public function w30(): int { return 30; }
    public function w31(): int { return 31; }
    public function w32(): int { return 32; }
    public function w33(): int { return 33; }
    public function w34(): int { return 34; }
    public function w35(): int { return 35; }
    public function w36(): int { return 36; }
    public function w37(): int { return 37; }
    public function w38(): int { return 38; }
    public function w39(): int { return 39; }
}

interface Left0 { function top(): string; }
interface Right0 extends Left0 { }
interface Left1 extends Left0, Right0 { }
interface Right1 extends Left0, Right0 { }
interface Left2 extends Left1, Right1 { }
interface Right2 extends Left1, Right1 { }
interface Left3 extends Left2, Right2 { }
interface Right3 extends Left2, Right2 { }
interface Left4 extends Left3, Right3 { }
interface Right4 extends Left3, Right3 { }
interface Left5 extends Left4, Right4 { }
interface Right5 extends Left4, Right4 { }
interface Left6 extends Left5, Right5 { }
interface Right6 extends Left5, Right5 { }
interface Left7 extends Left6, Right6 { }
interface Right7 extends Left6, Right6 { }
interface Left8 extends Left7, Right7 { }
interface Right8 extends Left7, Right7 { }
interface Left9 extends Left8, Right8 { }
interface Right9 extends Left8, Right8 { }
interface Left10 extends Left9, Right9 { }
interface Right10 extends Left9, Right9 { }
interface Left11 extends Left10, Right10 { }
interface Right11 extends Left10, Right10 { }
interface Left12 extends Left11, Right11 { }
interface Right12 extends Left11, Right11 { }
interface Left13 extends Left12, Right12 { }
interface Right13 extends Left12, Right12 { }
interface Left14 extends Left13, Right13 { }
interface Right14 extends Left13, Right13 { }
interface Left15 extends Left14, Right14 { }
interface Right15 extends Left14, Right14 { }
interface Left16 extends Left15, Right15 { }
interface Right16 extends Left15, Right15 { }
interface Left17 extends Left16, Right16 { }
interface Right17 extends Left16, Right16 { }
interface Left18 extends Left17, Right17 { }
interface Right18 extends Left17, Right17 { }
interface Left19 extends Left18, Right18 { }
interface Right19 extends Left18, Right18 { }
interface Left20 extends Left19, Right19 { }
interface Right20 extends Left19, Right19 { }
class DiamondImpl implements Left20 { public function top(): string { return "top"; } }

Deep100 deep = new DeepImpl();
print(deep.f());
Deep0 first = deep;
print(first.f());
Object any = deep;
print(any isClassOf Deep0);
print(((Deep50) any).f());

AllWide wide = new WideImpl();
print(wide.w0() + wide.w39());
Wide21 one = wide;
print(one.w21());

Left20 diamond = new DiamondImpl();
print(diamond.top());
Left0 top = diamond;
print(top.top());
print(diamond isClassOf Right7);

// An overloaded call looks for the way from Left20 up to each parameter type:
// there are 2^20 of them, and it used to try them all.
class Taker {
    public function take(Left0 x): string { return "Left0 " + x.top(); }
    public function take(Deep0 x): string { return "Deep0"; }
}
print(new Taker().take(diamond));
