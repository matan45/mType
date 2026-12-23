// print shows what string concatenation shows.
interface Op {
    function run(int a): int;
}
class Pet {
    public function toString(): string {
        return "pet";
    }
}

function hot(Op op): void {
    for (int i = 0; i < 2000; i++) {
        if (i == 1999) {
            print(op);
        }
    }
}

Op op = a -> a;
print(op);
print("" + op);
int[] numbers = [1, 2];
print(numbers);
print("" + numbers);
int[][] grid = [[1], [2, 3]];
print(grid);
Pet[] pets = [new Pet(), new Pet()];
print(pets);
hot(op);
