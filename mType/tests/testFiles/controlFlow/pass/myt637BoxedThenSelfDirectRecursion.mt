// MYT-637: a recursion that has already used much of the native stack
// (`outer`, ~4 KB boxed JIT frames through the call helper) runs a second,
// self-recursive one at its bottom (`inner`: the JIT calls itself directly,
// with large unboxed frames: 100 locals). The direct self-call only counted
// nested JIT frames (256), so with 1 MB of stack the process died with
// 0xC00000FD; it now also compares the stack with the thread's floor and
// falls back to the interpreter.

function work(int x): int {
    int t = 0;
    for (int r = 0; r < 3000; r = r + 1) {
        t = t + (r % 7);
    }
    return t + x;
}

function inner(int d): int {
    int v0 = d + 0; int v1 = v0 + 1; int v2 = v1 + 2; int v3 = v2 + 0; int v4 = v3 + 1; int v5 = v4 + 2; int v6 = v5 + 0; int v7 = v6 + 1; int v8 = v7 + 2; int v9 = v8 + 0;
    int v10 = v9 + 1; int v11 = v10 + 2; int v12 = v11 + 0; int v13 = v12 + 1; int v14 = v13 + 2; int v15 = v14 + 0; int v16 = v15 + 1; int v17 = v16 + 2; int v18 = v17 + 0; int v19 = v18 + 1;
    int v20 = v19 + 2; int v21 = v20 + 0; int v22 = v21 + 1; int v23 = v22 + 2; int v24 = v23 + 0; int v25 = v24 + 1; int v26 = v25 + 2; int v27 = v26 + 0; int v28 = v27 + 1; int v29 = v28 + 2;
    int v30 = v29 + 0; int v31 = v30 + 1; int v32 = v31 + 2; int v33 = v32 + 0; int v34 = v33 + 1; int v35 = v34 + 2; int v36 = v35 + 0; int v37 = v36 + 1; int v38 = v37 + 2; int v39 = v38 + 0;
    int v40 = v39 + 1; int v41 = v40 + 2; int v42 = v41 + 0; int v43 = v42 + 1; int v44 = v43 + 2; int v45 = v44 + 0; int v46 = v45 + 1; int v47 = v46 + 2; int v48 = v47 + 0; int v49 = v48 + 1;
    int v50 = v49 + 2; int v51 = v50 + 0; int v52 = v51 + 1; int v53 = v52 + 2; int v54 = v53 + 0; int v55 = v54 + 1; int v56 = v55 + 2; int v57 = v56 + 0; int v58 = v57 + 1; int v59 = v58 + 2;
    int v60 = v59 + 0; int v61 = v60 + 1; int v62 = v61 + 2; int v63 = v62 + 0; int v64 = v63 + 1; int v65 = v64 + 2; int v66 = v65 + 0; int v67 = v66 + 1; int v68 = v67 + 2; int v69 = v68 + 0;
    int v70 = v69 + 1; int v71 = v70 + 2; int v72 = v71 + 0; int v73 = v72 + 1; int v74 = v73 + 2; int v75 = v74 + 0; int v76 = v75 + 1; int v77 = v76 + 2; int v78 = v77 + 0; int v79 = v78 + 1;
    int v80 = v79 + 2; int v81 = v80 + 0; int v82 = v81 + 1; int v83 = v82 + 2; int v84 = v83 + 0; int v85 = v84 + 1; int v86 = v85 + 2; int v87 = v86 + 0; int v88 = v87 + 1; int v89 = v88 + 2;
    int v90 = v89 + 0; int v91 = v90 + 1; int v92 = v91 + 2; int v93 = v92 + 0; int v94 = v93 + 1; int v95 = v94 + 2; int v96 = v95 + 0; int v97 = v96 + 1; int v98 = v97 + 2; int v99 = v98 + 0;
    if (d == 0) {
        return v99 - v99;
    }
    return inner(d - 1) + 1;
}

function outer(int d): int {
    if (d == 0) {
        int s = 0;
        for (int k = 0; k < 300; k++) {
            s = s + inner(200);
        }
        return s + work(1) - work(1);
    }
    return outer(d - 1);
}

print("outer 165, inner 200: " + outer(165));

// Expected output:
// outer 165, inner 200: 60000
