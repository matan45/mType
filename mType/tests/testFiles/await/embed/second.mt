// Run by C++ (LibraryTestSuite_EventLoop) after another script on the same VM.
function async step(): Promise<void> {
    await delay(1);
}

await step();
