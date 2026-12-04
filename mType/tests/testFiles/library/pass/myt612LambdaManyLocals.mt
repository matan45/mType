// MYT-612: a lambda in a frame with many locals loads from .mtc and keeps
// its per-iteration captures there. A LAMBDA carries its captures as
// operands; the .mtc reader allowed 64 operands per instruction, so a lambda
// in a frame with about 15 locals could not be loaded (the cap is now 255).
interface Reader { function read(): int; }

function manyLocals(): int {
    int a0 = 0;
    int a1 = 1;
    int a2 = 2;
    int a3 = 3;
    int a4 = 4;
    int a5 = 5;
    int a6 = 6;
    int a7 = 7;
    int a8 = 8;
    int a9 = 9;
    int a10 = 10;
    int a11 = 11;
    int a12 = 12;
    int a13 = 13;
    int a14 = 14;
    int a15 = 15;
    int a16 = 16;
    int a17 = 17;
    int a18 = 18;
    int a19 = 19;
    int a20 = 20;
    int a21 = 21;
    int a22 = 22;
    int a23 = 23;
    int a24 = 24;
    int a25 = 25;
    int a26 = 26;
    int a27 = 27;
    int a28 = 28;
    int a29 = 29;
    int a30 = 30;
    int a31 = 31;
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        int v = i + a31;
        rs[i] = () -> v;
    }
    return rs[0].read() * 10000 + rs[1].read() * 100 + rs[2].read();
}

print(manyLocals());

// Expected output:
// 313233
