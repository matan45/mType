// MYT-350 (fixed; was a keep-failing canary): nested for-each over int[][]
// keeps the inner element type. The outer for-each binds `row` as int[]; the
// inner for-each used to type `v` as Object and reject the loop with MT-E2007.

function main(): void {
    int[][] matrix = [[1, 2, 3], [4, 5, 6]];

    int sum = 0;
    for (int[] row : matrix) {
        for (int v : row) {
            sum = sum + v;
        }
    }
    print("sum=" + sum);
}

main();

// Expected output (when MYT-350 is fixed):
// sum=21
