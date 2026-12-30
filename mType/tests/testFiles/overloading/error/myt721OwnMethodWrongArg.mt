class Calc {
    public function twice(int n): int { return n * 2; }
    public function run(): void { twice("x"); }
}
new Calc().run();
