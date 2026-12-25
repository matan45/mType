class Page {
    public constructor() { }
    public async function load(): Promise<Page> {
        return new Page();
    }
}
