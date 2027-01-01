// Run by C++ (LibraryTestSuite_EventLoop): never ends on its own.
function async poll(): Promise<void> {
    while (true) {
        await delay(1);
    }
}

await poll();
