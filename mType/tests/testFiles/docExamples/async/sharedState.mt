class Stock {
    public int left = 1;

    public constructor() { }

    public function async buy(string who): Promise<void> {
        if (this.left > 0) {
            await delay(5);             // others run here
            this.left = this.left - 1;
            print(who + " buys, left: " + this.left);
        }
    }
}

Stock stock = new Stock();
Promise<void> a = stock.buy("ann");
Promise<void> b = stock.buy("bob");
await a;
await b;
