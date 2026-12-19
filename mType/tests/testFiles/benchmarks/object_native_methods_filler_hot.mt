// MYT-650: hashCode, equals and toString on classes that declare none, so every
// call runs the native Object method after the lookup for its bytecode misses.
// That lookup scanned every compiled function per call, so its cost grew with
// the size of the program; it is an index now. object_native_methods_hot.mt and
// object_native_methods_filler_hot.mt differ only by a class of 300 one-line
// methods, and should take the same time. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// The classes hold a string: an int-only class gets synthesized equals and
// hashCode (MYT-274) and would not take the native path.

class Shape {
    public string tag;
    public constructor(string tag) { this.tag = tag; }
}

class Circle extends Shape {
    public constructor(string tag) : super(tag) {}
}

// 300 one-line methods: only their number matters.
class Filler {
    public constructor() {}
    public function m0(): int { return 0; }
    public function m1(): int { return 1; }
    public function m2(): int { return 2; }
    public function m3(): int { return 3; }
    public function m4(): int { return 4; }
    public function m5(): int { return 5; }
    public function m6(): int { return 6; }
    public function m7(): int { return 7; }
    public function m8(): int { return 8; }
    public function m9(): int { return 9; }
    public function m10(): int { return 10; }
    public function m11(): int { return 11; }
    public function m12(): int { return 12; }
    public function m13(): int { return 13; }
    public function m14(): int { return 14; }
    public function m15(): int { return 15; }
    public function m16(): int { return 16; }
    public function m17(): int { return 17; }
    public function m18(): int { return 18; }
    public function m19(): int { return 19; }
    public function m20(): int { return 20; }
    public function m21(): int { return 21; }
    public function m22(): int { return 22; }
    public function m23(): int { return 23; }
    public function m24(): int { return 24; }
    public function m25(): int { return 25; }
    public function m26(): int { return 26; }
    public function m27(): int { return 27; }
    public function m28(): int { return 28; }
    public function m29(): int { return 29; }
    public function m30(): int { return 30; }
    public function m31(): int { return 31; }
    public function m32(): int { return 32; }
    public function m33(): int { return 33; }
    public function m34(): int { return 34; }
    public function m35(): int { return 35; }
    public function m36(): int { return 36; }
    public function m37(): int { return 37; }
    public function m38(): int { return 38; }
    public function m39(): int { return 39; }
    public function m40(): int { return 40; }
    public function m41(): int { return 41; }
    public function m42(): int { return 42; }
    public function m43(): int { return 43; }
    public function m44(): int { return 44; }
    public function m45(): int { return 45; }
    public function m46(): int { return 46; }
    public function m47(): int { return 47; }
    public function m48(): int { return 48; }
    public function m49(): int { return 49; }
    public function m50(): int { return 50; }
    public function m51(): int { return 51; }
    public function m52(): int { return 52; }
    public function m53(): int { return 53; }
    public function m54(): int { return 54; }
    public function m55(): int { return 55; }
    public function m56(): int { return 56; }
    public function m57(): int { return 57; }
    public function m58(): int { return 58; }
    public function m59(): int { return 59; }
    public function m60(): int { return 60; }
    public function m61(): int { return 61; }
    public function m62(): int { return 62; }
    public function m63(): int { return 63; }
    public function m64(): int { return 64; }
    public function m65(): int { return 65; }
    public function m66(): int { return 66; }
    public function m67(): int { return 67; }
    public function m68(): int { return 68; }
    public function m69(): int { return 69; }
    public function m70(): int { return 70; }
    public function m71(): int { return 71; }
    public function m72(): int { return 72; }
    public function m73(): int { return 73; }
    public function m74(): int { return 74; }
    public function m75(): int { return 75; }
    public function m76(): int { return 76; }
    public function m77(): int { return 77; }
    public function m78(): int { return 78; }
    public function m79(): int { return 79; }
    public function m80(): int { return 80; }
    public function m81(): int { return 81; }
    public function m82(): int { return 82; }
    public function m83(): int { return 83; }
    public function m84(): int { return 84; }
    public function m85(): int { return 85; }
    public function m86(): int { return 86; }
    public function m87(): int { return 87; }
    public function m88(): int { return 88; }
    public function m89(): int { return 89; }
    public function m90(): int { return 90; }
    public function m91(): int { return 91; }
    public function m92(): int { return 92; }
    public function m93(): int { return 93; }
    public function m94(): int { return 94; }
    public function m95(): int { return 95; }
    public function m96(): int { return 96; }
    public function m97(): int { return 97; }
    public function m98(): int { return 98; }
    public function m99(): int { return 99; }
    public function m100(): int { return 100; }
    public function m101(): int { return 101; }
    public function m102(): int { return 102; }
    public function m103(): int { return 103; }
    public function m104(): int { return 104; }
    public function m105(): int { return 105; }
    public function m106(): int { return 106; }
    public function m107(): int { return 107; }
    public function m108(): int { return 108; }
    public function m109(): int { return 109; }
    public function m110(): int { return 110; }
    public function m111(): int { return 111; }
    public function m112(): int { return 112; }
    public function m113(): int { return 113; }
    public function m114(): int { return 114; }
    public function m115(): int { return 115; }
    public function m116(): int { return 116; }
    public function m117(): int { return 117; }
    public function m118(): int { return 118; }
    public function m119(): int { return 119; }
    public function m120(): int { return 120; }
    public function m121(): int { return 121; }
    public function m122(): int { return 122; }
    public function m123(): int { return 123; }
    public function m124(): int { return 124; }
    public function m125(): int { return 125; }
    public function m126(): int { return 126; }
    public function m127(): int { return 127; }
    public function m128(): int { return 128; }
    public function m129(): int { return 129; }
    public function m130(): int { return 130; }
    public function m131(): int { return 131; }
    public function m132(): int { return 132; }
    public function m133(): int { return 133; }
    public function m134(): int { return 134; }
    public function m135(): int { return 135; }
    public function m136(): int { return 136; }
    public function m137(): int { return 137; }
    public function m138(): int { return 138; }
    public function m139(): int { return 139; }
    public function m140(): int { return 140; }
    public function m141(): int { return 141; }
    public function m142(): int { return 142; }
    public function m143(): int { return 143; }
    public function m144(): int { return 144; }
    public function m145(): int { return 145; }
    public function m146(): int { return 146; }
    public function m147(): int { return 147; }
    public function m148(): int { return 148; }
    public function m149(): int { return 149; }
    public function m150(): int { return 150; }
    public function m151(): int { return 151; }
    public function m152(): int { return 152; }
    public function m153(): int { return 153; }
    public function m154(): int { return 154; }
    public function m155(): int { return 155; }
    public function m156(): int { return 156; }
    public function m157(): int { return 157; }
    public function m158(): int { return 158; }
    public function m159(): int { return 159; }
    public function m160(): int { return 160; }
    public function m161(): int { return 161; }
    public function m162(): int { return 162; }
    public function m163(): int { return 163; }
    public function m164(): int { return 164; }
    public function m165(): int { return 165; }
    public function m166(): int { return 166; }
    public function m167(): int { return 167; }
    public function m168(): int { return 168; }
    public function m169(): int { return 169; }
    public function m170(): int { return 170; }
    public function m171(): int { return 171; }
    public function m172(): int { return 172; }
    public function m173(): int { return 173; }
    public function m174(): int { return 174; }
    public function m175(): int { return 175; }
    public function m176(): int { return 176; }
    public function m177(): int { return 177; }
    public function m178(): int { return 178; }
    public function m179(): int { return 179; }
    public function m180(): int { return 180; }
    public function m181(): int { return 181; }
    public function m182(): int { return 182; }
    public function m183(): int { return 183; }
    public function m184(): int { return 184; }
    public function m185(): int { return 185; }
    public function m186(): int { return 186; }
    public function m187(): int { return 187; }
    public function m188(): int { return 188; }
    public function m189(): int { return 189; }
    public function m190(): int { return 190; }
    public function m191(): int { return 191; }
    public function m192(): int { return 192; }
    public function m193(): int { return 193; }
    public function m194(): int { return 194; }
    public function m195(): int { return 195; }
    public function m196(): int { return 196; }
    public function m197(): int { return 197; }
    public function m198(): int { return 198; }
    public function m199(): int { return 199; }
    public function m200(): int { return 200; }
    public function m201(): int { return 201; }
    public function m202(): int { return 202; }
    public function m203(): int { return 203; }
    public function m204(): int { return 204; }
    public function m205(): int { return 205; }
    public function m206(): int { return 206; }
    public function m207(): int { return 207; }
    public function m208(): int { return 208; }
    public function m209(): int { return 209; }
    public function m210(): int { return 210; }
    public function m211(): int { return 211; }
    public function m212(): int { return 212; }
    public function m213(): int { return 213; }
    public function m214(): int { return 214; }
    public function m215(): int { return 215; }
    public function m216(): int { return 216; }
    public function m217(): int { return 217; }
    public function m218(): int { return 218; }
    public function m219(): int { return 219; }
    public function m220(): int { return 220; }
    public function m221(): int { return 221; }
    public function m222(): int { return 222; }
    public function m223(): int { return 223; }
    public function m224(): int { return 224; }
    public function m225(): int { return 225; }
    public function m226(): int { return 226; }
    public function m227(): int { return 227; }
    public function m228(): int { return 228; }
    public function m229(): int { return 229; }
    public function m230(): int { return 230; }
    public function m231(): int { return 231; }
    public function m232(): int { return 232; }
    public function m233(): int { return 233; }
    public function m234(): int { return 234; }
    public function m235(): int { return 235; }
    public function m236(): int { return 236; }
    public function m237(): int { return 237; }
    public function m238(): int { return 238; }
    public function m239(): int { return 239; }
    public function m240(): int { return 240; }
    public function m241(): int { return 241; }
    public function m242(): int { return 242; }
    public function m243(): int { return 243; }
    public function m244(): int { return 244; }
    public function m245(): int { return 245; }
    public function m246(): int { return 246; }
    public function m247(): int { return 247; }
    public function m248(): int { return 248; }
    public function m249(): int { return 249; }
    public function m250(): int { return 250; }
    public function m251(): int { return 251; }
    public function m252(): int { return 252; }
    public function m253(): int { return 253; }
    public function m254(): int { return 254; }
    public function m255(): int { return 255; }
    public function m256(): int { return 256; }
    public function m257(): int { return 257; }
    public function m258(): int { return 258; }
    public function m259(): int { return 259; }
    public function m260(): int { return 260; }
    public function m261(): int { return 261; }
    public function m262(): int { return 262; }
    public function m263(): int { return 263; }
    public function m264(): int { return 264; }
    public function m265(): int { return 265; }
    public function m266(): int { return 266; }
    public function m267(): int { return 267; }
    public function m268(): int { return 268; }
    public function m269(): int { return 269; }
    public function m270(): int { return 270; }
    public function m271(): int { return 271; }
    public function m272(): int { return 272; }
    public function m273(): int { return 273; }
    public function m274(): int { return 274; }
    public function m275(): int { return 275; }
    public function m276(): int { return 276; }
    public function m277(): int { return 277; }
    public function m278(): int { return 278; }
    public function m279(): int { return 279; }
    public function m280(): int { return 280; }
    public function m281(): int { return 281; }
    public function m282(): int { return 282; }
    public function m283(): int { return 283; }
    public function m284(): int { return 284; }
    public function m285(): int { return 285; }
    public function m286(): int { return 286; }
    public function m287(): int { return 287; }
    public function m288(): int { return 288; }
    public function m289(): int { return 289; }
    public function m290(): int { return 290; }
    public function m291(): int { return 291; }
    public function m292(): int { return 292; }
    public function m293(): int { return 293; }
    public function m294(): int { return 294; }
    public function m295(): int { return 295; }
    public function m296(): int { return 296; }
    public function m297(): int { return 297; }
    public function m298(): int { return 298; }
    public function m299(): int { return 299; }
}

Shape[] objs = new Shape[3];
objs[0] = new Shape("s");
objs[1] = new Circle("c");
objs[2] = new Shape("t");

int N = 450000;
int stable = 0;
int same = 0;
int texts = 0;
for (int i = 0; i < N; i = i + 1) {
    Shape s = objs[i % 3];
    if (s.hashCode() != 0 || s.hashCode() == 0) {
        stable = stable + 1;
    }
    if (s.equals(objs[0])) {
        same = same + 1;
    }
    if (i % 8 == 0) {
        if (s.toString() != "") {
            texts = texts + 1;
        }
    }
}

print("object_native_methods_filler_hot stable=" + stable + " same=" + same + " texts=" + texts);
