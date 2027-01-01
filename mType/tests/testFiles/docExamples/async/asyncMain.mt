class Message {
    private string text;

    public constructor(string text) {
        this.text = text;
    }

    public function getText(): string {
        return this.text;
    }
}

function async getMessage(): Promise<Message> {
    return new Message("Hello from async");
}

function async main(): Promise<Message> {
    Message msg = await getMessage();
    print("Result: " + msg.getText());
    return msg;
}

main();
