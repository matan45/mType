// Error: the await of a Promise<void> gives no value to store.

int x = await delay(1);
print(x);
