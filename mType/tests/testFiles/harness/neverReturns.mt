// The deadline of the test harness (MYT-683): the script never gives control back.
print("before");
int n = 0;
while (true) { n = n + 1; }
