// MYT-738: loops over a global array, in a compiled function and in a loop
// that is compiled while it runs.
int[] heap = new int[64];
int size = 0;
bool descending = false;

function push(int value): void
{
    heap[size] = value;
    int i = size;
    size = size + 1;
    while (i > 0)
    {
        int parent = (i - 1) / 2;
        if (heap[parent] <= heap[i])
        {
            break;
        }
        int swap = heap[parent];
        heap[parent] = heap[i];
        heap[i] = swap;
        i = parent;
    }
}

function pop(): int
{
    int top = heap[0];
    size = size - 1;
    heap[0] = heap[size];
    int i = 0;
    while (2 * i + 1 < size)
    {
        int child = 2 * i + 1;
        if (child + 1 < size && heap[child + 1] < heap[child])
        {
            child = child + 1;
        }
        if (heap[i] <= heap[child])
        {
            break;
        }
        int swap = heap[child];
        heap[child] = heap[i];
        heap[i] = swap;
        i = child;
    }
    return top;
}

int checksum = 0;
for (int round = 0; round < 60; round++)
{
    for (int k = 0; k < 20; k++)
    {
        push((round * 31 + k * 17) % 101);
    }
    int previous = -1;
    while (size > 0)
    {
        int next = pop();
        if (next < previous)
        {
            print("not sorted");
        }
        previous = next;
        checksum = (checksum * 3 + next) % 1000003;
    }
}
print(checksum);

// At the top level, with a global size, a global condition and a global index.
int[] cells = new int[size + 50];
int at = 0;
int turns = 0;
while (turns < 3000)
{
    if (descending)
    {
        cells[at] = cells[at] - 1;
    }
    else
    {
        cells[at] = cells[at] + turns % 7;
    }
    at = (at + 1) % cells.length;
    if (at == 0)
    {
        descending = !descending;
    }
    turns = turns + 1;
}
int sum = 0;
for (int i = 0; i < cells.length; i++)
{
    sum = sum + cells[i];
}
print(sum);
