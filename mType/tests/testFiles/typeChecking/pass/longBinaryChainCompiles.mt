// A long chain of binary operations compiles in time linear in its length.
// Type inference asked for each operand's type more than once per operation
// (inferBinaryOperationType, then BoxOperatorPlan, then the class name), so a
// chain was inferred 2^n times: 24 terms took 30 seconds, and this file did
// not finish compiling. Found while writing the MYT-613 fixtures.
// Three shapes: primitives, boxes (operator methods) and string concatenation.

import * from "../../lib/primitives/Int.mt";

int v0 = 0;
int v1 = 1;
int v2 = 2;
int v3 = 3;
int v4 = 4;
int v5 = 5;
int v6 = 6;
int v7 = 7;
int v8 = 8;
int v9 = 9;
int v10 = 10;
int v11 = 11;
int v12 = 12;
int v13 = 13;
int v14 = 14;
int v15 = 15;
int v16 = 16;
int v17 = 17;
int v18 = 18;
int v19 = 19;
int v20 = 20;
int v21 = 21;
int v22 = 22;
int v23 = 23;
int v24 = 24;
int v25 = 25;
int v26 = 26;
int v27 = 27;
int v28 = 28;
int v29 = 29;
int v30 = 30;
int v31 = 31;
int v32 = 32;
int v33 = 33;
int v34 = 34;
int v35 = 35;
int v36 = 36;
int v37 = 37;
int v38 = 38;
int v39 = 39;
int v40 = 40;
int v41 = 41;
int v42 = 42;
int v43 = 43;
int v44 = 44;
int v45 = 45;
int v46 = 46;
int v47 = 47;
int v48 = 48;
int v49 = 49;
int v50 = 50;
int v51 = 51;
int v52 = 52;
int v53 = 53;
int v54 = 54;
int v55 = 55;
int v56 = 56;
int v57 = 57;
int v58 = 58;
int v59 = 59;
Int b0 = new Int(0);
Int b1 = new Int(1);
Int b2 = new Int(2);
Int b3 = new Int(3);
Int b4 = new Int(4);
Int b5 = new Int(5);
Int b6 = new Int(6);
Int b7 = new Int(7);
Int b8 = new Int(8);
Int b9 = new Int(9);
Int b10 = new Int(10);
Int b11 = new Int(11);
Int b12 = new Int(12);
Int b13 = new Int(13);
Int b14 = new Int(14);
Int b15 = new Int(15);
Int b16 = new Int(16);
Int b17 = new Int(17);
Int b18 = new Int(18);
Int b19 = new Int(19);
Int b20 = new Int(20);
Int b21 = new Int(21);
Int b22 = new Int(22);
Int b23 = new Int(23);
Int b24 = new Int(24);
Int b25 = new Int(25);
Int b26 = new Int(26);
Int b27 = new Int(27);
Int b28 = new Int(28);
Int b29 = new Int(29);

int primitiveSum = v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28 + v29 + v30 + v31 + v32 + v33 + v34 + v35 + v36 + v37 + v38 + v39 + v40 + v41 + v42 + v43 + v44 + v45 + v46 + v47 + v48 + v49 + v50 + v51 + v52 + v53 + v54 + v55 + v56 + v57 + v58 + v59;
Int boxSum = b0 + b1 + b2 + b3 + b4 + b5 + b6 + b7 + b8 + b9 + b10 + b11 + b12 + b13 + b14 + b15 + b16 + b17 + b18 + b19 + b20 + b21 + b22 + b23 + b24 + b25 + b26 + b27 + b28 + b29;
string joined = "n" + v0 + "-" + v3 + "-" + v6 + "-" + v9 + "-" + v12 + "-" + v15 + "-" + v18 + "-" + v21 + "-" + v24 + "-" + v27 + "-" + v30 + "-" + v33 + "-" + v36 + "-" + v39 + "-" + v42 + "-" + v45 + "-" + v48 + "-" + v51 + "-" + v54 + "-" + v57;
bool allSmall = v0 < 100 && v1 < 100 && v2 < 100 && v3 < 100 && v4 < 100 && v5 < 100 && v6 < 100 && v7 < 100 && v8 < 100 && v9 < 100 && v10 < 100 && v11 < 100 && v12 < 100 && v13 < 100 && v14 < 100 && v15 < 100 && v16 < 100 && v17 < 100 && v18 < 100 && v19 < 100 && v20 < 100 && v21 < 100 && v22 < 100 && v23 < 100 && v24 < 100 && v25 < 100 && v26 < 100 && v27 < 100 && v28 < 100 && v29 < 100 && v30 < 100 && v31 < 100 && v32 < 100 && v33 < 100 && v34 < 100 && v35 < 100 && v36 < 100 && v37 < 100 && v38 < 100 && v39 < 100;

print(primitiveSum);
print(boxSum.getValue());
print(joined);
print(allSmall);

// Expected output:
// 1770
// 435
// n0-3-6-9-12-15-18-21-24-27-30-33-36-39-42-45-48-51-54-57
// true
