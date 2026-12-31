// The deadline of the test harness (MYT-683): the loop always has work.
print("before");
while (true) { await delay(1); }
