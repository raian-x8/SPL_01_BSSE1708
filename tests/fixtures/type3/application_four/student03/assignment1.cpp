int search(int values[], int size, int target)
{
    for (int index = 0; index < size; ++index)
    {
        if (values[index] == target)
        {
            return index;
        }
    }

    return -1;
}