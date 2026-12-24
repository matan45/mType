import * from "../../lib/exceptions/Exception.mt";

function fail(int n): int {
    if (n > 1000) { throw new Exception("n is " + n); }
    return n;
}
function down(int n, int limit): int {
    if (n == limit) { return fail(limit + 1000); }
    return down(n + 1, limit);
}
for (int i = 0; i < 4; i++) {
    try {
        down(0, 5);
    } catch (Exception e) {
        if (i == 3) { print(e.getStackTrace()); }
    }
}
