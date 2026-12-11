// MYT-613: a lambda captures the variables its body names, not every variable
// in scope. A LAMBDA instruction holds two operands per capture and at most
// 255 operands, so a lambda written in a function with 140 locals failed to
// compile ("A lambda here captures too many variables (141)") even when it
// used one of them.
// The second half checks what must still be captured: a variable only a
// nested lambda names (the lambda in between captures it for the nested one),
// and a variable the lambda assigns.

import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/primitives/Int.mt";

function get(Supplier<Int> s): Int { return s.get(); }
function run(Consumer<Int> c, Int x): void { c.accept(x); }

function manyLocals(): int {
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
    int v60 = 60;
    int v61 = 61;
    int v62 = 62;
    int v63 = 63;
    int v64 = 64;
    int v65 = 65;
    int v66 = 66;
    int v67 = 67;
    int v68 = 68;
    int v69 = 69;
    int v70 = 70;
    int v71 = 71;
    int v72 = 72;
    int v73 = 73;
    int v74 = 74;
    int v75 = 75;
    int v76 = 76;
    int v77 = 77;
    int v78 = 78;
    int v79 = 79;
    int v80 = 80;
    int v81 = 81;
    int v82 = 82;
    int v83 = 83;
    int v84 = 84;
    int v85 = 85;
    int v86 = 86;
    int v87 = 87;
    int v88 = 88;
    int v89 = 89;
    int v90 = 90;
    int v91 = 91;
    int v92 = 92;
    int v93 = 93;
    int v94 = 94;
    int v95 = 95;
    int v96 = 96;
    int v97 = 97;
    int v98 = 98;
    int v99 = 99;
    int v100 = 100;
    int v101 = 101;
    int v102 = 102;
    int v103 = 103;
    int v104 = 104;
    int v105 = 105;
    int v106 = 106;
    int v107 = 107;
    int v108 = 108;
    int v109 = 109;
    int v110 = 110;
    int v111 = 111;
    int v112 = 112;
    int v113 = 113;
    int v114 = 114;
    int v115 = 115;
    int v116 = 116;
    int v117 = 117;
    int v118 = 118;
    int v119 = 119;
    int v120 = 120;
    int v121 = 121;
    int v122 = 122;
    int v123 = 123;
    int v124 = 124;
    int v125 = 125;
    int v126 = 126;
    int v127 = 127;
    int v128 = 128;
    int v129 = 129;
    int v130 = 130;
    int v131 = 131;
    int v132 = 132;
    int v133 = 133;
    int v134 = 134;
    int v135 = 135;
    int v136 = 136;
    int v137 = 137;
    int v138 = 138;
    int v139 = 139;
    Int picked = get(() -> new Int(v7 + v139));
    return picked.getValue() + (v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28 + v29 + v30 + v31 + v32 + v33 + v34 + v35 + v36 + v37 + v38 + v39 + v40 + v41 + v42 + v43 + v44 + v45 + v46 + v47 + v48 + v49 + v50 + v51 + v52 + v53 + v54 + v55 + v56 + v57 + v58 + v59 + v60 + v61 + v62 + v63 + v64 + v65 + v66 + v67 + v68 + v69 + v70 + v71 + v72 + v73 + v74 + v75 + v76 + v77 + v78 + v79 + v80 + v81 + v82 + v83 + v84 + v85 + v86 + v87 + v88 + v89 + v90 + v91 + v92 + v93 + v94 + v95 + v96 + v97 + v98 + v99 + v100 + v101 + v102 + v103 + v104 + v105 + v106 + v107 + v108 + v109 + v110 + v111 + v112 + v113 + v114 + v115 + v116 + v117 + v118 + v119 + v120 + v121 + v122 + v123 + v124 + v125 + v126 + v127 + v128 + v129 + v130 + v131 + v132 + v133 + v134 + v135 + v136 + v137 + v138 + v139);
}

function nestedOnly(): int {
    int outer = 5;
    int unused = 100;
    Int seen = get(() -> get(() -> new Int(outer * 2)));
    return seen.getValue() + unused;
}

function assigned(): int {
    int total = 0;
    int untouched = 3;
    run(k -> { total = total + k.getValue(); }, new Int(4));
    run(k -> { total = total + k.getValue(); }, new Int(6));
    return total * 10 + untouched;
}

print(manyLocals());
print(nestedOnly());
print(assigned());

// Expected output:
// 9876
// 110
// 103
