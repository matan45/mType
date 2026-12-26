abstract class Page {
    public constructor() { }
    public abstract async function load(): Promise<Page>;
}
