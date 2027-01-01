function async heartbeat(): Promise<void> {
    for (int i = 1; i <= 3; i++) {
        await delay(10);
        print("beat " + i);
    }
}

heartbeat();                          // nobody awaits it
print("last line of the script");
