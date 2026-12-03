int modifiedSearch(int a[], int n, int key)
{
    int comparisons = 0;

    for (int i = 0; i < n; ++i)
    {
        ++comparisons;

        if (a[i] == key)
        {
            return i;
        }
    }

    return -1;
}