// MYT-738: an index that is set to 0 and then to -1 before a loop over an array.
function indexOf(int[] values, int wanted): int
{
    int found = 0;
    found = -1;
    for (int i = 0; i < values.length; i++)
    {
        if (values[i] == wanted)
        {
            found = i;
            break;
        }
    }
    return found;
}

// The two stores stand in the loop, and the loop is compiled while it runs.
function lastIndexes(int[] values, int rounds): int
{
    int sum = 0;
    for (int round = 0; round < rounds; round++)
    {
        int last = 0;
        last = -1;
        for (int i = 0; i < values.length; i++)
        {
            if (values[i] % 7 == round % 9)
            {
                last = i;
            }
        }
        sum = sum + last;
    }
    return sum;
}

int[] values = new int[40];
for (int i = 0; i < 40; i++)
{
    values[i] = i * 3;
}
int total = 0;
for (int round = 0; round < 700; round++)
{
    total = total + indexOf(values, round % 130);
}
print(total);
print(lastIndexes(values, 1500));
